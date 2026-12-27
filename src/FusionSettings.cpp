#include "pch.h"
#include "Translation.h"
#include "FusionSettings.h"
#include "Config.h"
#include "FusionIntegration.h"
#include "Mechanics.h"
#include <fusionframework/Config.h>
#include <fusionframework/Translations.h>
#include <fusionframework/Task.h>
#include <fusionframework/Paths.h>
#include <fusionframework/SettingsBackup.h>
#include <vector>
#include <fusionui/Settings.h>
#include <fusionui/modern/Widgets.h>
#include <cmath>
#include <atomic>
#include <algorithm>

namespace WRF::FusionSettings
{
    namespace
    {
        namespace cfg = fusionframework::config;
        namespace w = fusionui::modern::w;
        struct Option {
            const char *table, *key, *group, *label, *help, *first, *second, *third;
            double low, high, step;
        };
        #include "FusionOptions.inl"

        const cfg::Document& Defaults()
        {
            static const auto doc = cfg::Document::Parse(defaults);
            return doc;
        }

        cfg::Store& Store()
        {
            static const auto path = fusionframework::paths::GameRoot() / "Data/F4SE/Plugins/WeaponRequirementsFramework.toml";
            static cfg::Store store(path, defaults);
            return store;
        }

        void QueueReload()
        {
            if (auto* tasks = F4SE::GetTaskInterface())
                tasks->AddTask([] {
                    WRF::Fusion::ReloadSettings();
                    Mechanics::RefreshStatus(RE::PlayerCharacter::GetSingleton());
                });
        }

        void RegisterBackup()
        {
            namespace backup = fusionframework::backup;
            std::vector<backup::Label> labels;
            for (const auto& o : options) labels.push_back({o.table, o.key, o.label});
            const auto result = backup::Register({sizeof(backup::FileV1), "WeaponRequirementsFramework", "$WRF_DisplayName",
                labels.data(), static_cast<std::uint32_t>(labels.size()), QueueReload});
            if (result == backup::Result::Registered)
                REX::INFO("[WRF] Fusion backup v1 registered file=WeaponRequirementsFramework.toml labels={}", labels.size());
            else if (result == backup::Result::Unavailable)
                REX::WARN("[WRF] Fusion backup v1 unavailable. Settings remain local. Install a Framework build with third-party backups.");
            else
                REX::ERROR("[WRF] Fusion backup v1 registration rejected for WeaponRequirementsFramework.toml");
        }

        struct Row {
            Option spec;
            std::string group, label, help, first, second, third;
        };


        class Page final : public fusionui::Client
        {
        public:
            std::vector<Row> rows;
            std::string error;
            std::uint32_t generation{};

            void Refresh()
            {
                const auto current = fusionframework::translations::detail::FrameworkGeneration();
                if (!rows.empty() && generation == current) return;
                generation = current;
                error = L10n::T("$WRF_SaveFailed");
                rows.clear();
                for (const auto& o : options)
                    rows.push_back({o, L10n::T(o.group), L10n::T(o.label), L10n::T(o.help), L10n::T(o.first), L10n::T(o.second), L10n::T(o.third)});
            }
            std::string_view active;
            bool scrollTop{};

            void DrawSettingsNavigation(const fusionui::FrameContext&) override
            {
                Refresh();
                std::string_view previous;
                for (const auto& row : rows) {
                    const std::string_view key = row.spec.group;
                    if (key == previous) continue;
                    previous = key;
                    if (w::NavigationItem(row.spec.group, row.group.c_str(), nullptr, active == key)) {
                        active = key;
                        scrollTop = true;
                    }
                }
            }
            bool failed{};
            bool pending{};
            cfg::Document edits;

            void Apply(bool reset)
            {
                if (!reset && !pending) return;
                const bool saved = Store().Update([&](cfg::Document& doc) {
                    doc.Overlay(reset ? Defaults() : edits);
                });
                REX::INFO("[WRF] settings action={} saved={}", reset ? "reset" : "edit", saved);
                failed = !saved;
                edits = {};
                pending = false;
                if (saved) QueueReload();
            }

            void Draw(const fusionui::FrameContext&) override
            {
                Refresh();
                if (const auto jump = fusionui::TakeSettingsJump(*this)) {
                    for (const auto& row : rows) {
                        if (jump->page == std::string("@") + row.spec.group) {
                            active = row.spec.group;
                            scrollTop = false;
                            break;
                        }
                    }
                }
                if (std::exchange(scrollTop, false)) ImGui::SetScrollY(0);
                const bool searching = !fusionui::SettingsSearch().empty();
                const auto snapshot = Store().LoadShared();
                cfg::Document draft;
                if (pending) { draft = *snapshot; draft.Overlay(edits); }
                const auto& doc = pending ? draft : *snapshot;
                if (failed) w::Callout(error, w::Tone::Error);
                std::string_view heading;
                for (const auto& row : rows) {
                    if (!searching && active != row.spec.group) continue;
                    if (!fusionui::SettingsMatches(row.label, row.help)) continue;
                    if (heading != row.group) {
                        heading = row.group;
                        w::Heading(heading);
                    }
                    const auto& [table, key, group, label, help, first, second, third, low, high, step] = row.spec;
                    const auto& base = Defaults();
                    const auto* original = base.Find(table, key);
                    const auto* current = doc.Find(table, key);
                    const bool changed = current && *current != *original;
                    ImGui::PushID(key);
                    w::BeginRow(row.label, changed);
                    if (w::RowReset(changed)) {
                        if (*key == 'b') edits.Set(table, key, original->as_boolean());
                        else if (*key == 'i') edits.Set(table, key, original->as_integer());
                        else if (*key == 's') edits.Set(table, key, std::string(original->as_string()));
                        else edits.Set(table, key, original->as_floating());
                        pending = true;
                    }
                    if (*first) {
                        const char* choices[]{row.first.c_str(), row.second.c_str(), row.third.c_str()};
                        const int selected = *key == 'b' ? int(doc.GetBool(table, key, base.GetBool(table, key, false))) :
                            int(doc.GetInt(table, key, base.GetInt(table, key, 0)));
                        const auto picked = w::Segmented("##choice", std::span(choices).first(*third ? 3 : 2), std::clamp(selected, 0, *third ? 2 : 1));
                        if (picked >= 0 && picked != selected) {
                            if (*key == 'b') edits.Set(table, key, picked != 0);
                            else edits.Set(table, key, picked);
                            pending = true;
                        }
                    } else if (*key == 'b') {
                        const bool on = doc.GetBool(table, key, base.GetBool(table, key, false));
                        if (w::Switch("##enabled", on)) {
                            edits.Set(table, key, !on);
                            pending = true;
                        }
                    } else if (*key == 'i') {
                        int value = int(doc.GetInt(table, key, base.GetInt(table, key, 0)));
                        if (w::SliderInt("##integer", value, int(low), int(high))) {
                            edits.Set(table, key, value);
                            pending = true;
                        }
                    } else {
                        float value = float(doc.GetFloat(table, key, base.GetFloat(table, key, 0)));
                        if (w::SliderFloat("##number", value, float(low), float(high), step < .01 ? "%.3f" : step < 1 ? "%.2f" : "%.0f")) {
                            edits.Set(table, key, float(std::clamp(std::round(value / step) * step, low, high)));
                            pending = true;
                        }
                    }
                    w::EndRow(row.help);
                    ImGui::PopID();
                }
                if (pending && !ImGui::IsMouseDown(ImGuiMouseButton_Left)) Apply(false);
            }
            void OnFocusChanged(bool focused) override { if (!focused) Apply(false); }
        };
        Page page;
    }

    void Read(Config& config)
    {
        const auto snapshot = Store().LoadShared();
        const auto& doc = *snapshot;
        const auto& base = Defaults();
        const auto bounded = [&](const char* section, const char* key, double low, double high) {
            const auto fallback = base.GetFloat(section, key, 0);
            const auto value = doc.GetFloat(section, key, fallback);
            return static_cast<float>(std::isfinite(value) ? std::clamp(value, low, high) : fallback);
        };
        config.bModEnabled = doc.GetBool("Main", "bModEnabled", base.GetBool("Main", "bModEnabled", false));
        config.bDebugMode = doc.GetBool("Main", "bDebugMode", base.GetBool("Main", "bDebugMode", false));
        config.iAmmoCalcMode = static_cast<Config::AmmoCalcMode>(std::clamp<std::int64_t>(doc.GetInt("Modifiers", "iAmmoCalcMode", base.GetInt("Modifiers", "iAmmoCalcMode", 0)), 0, 1));
        config.bEnableAmmoReq = doc.GetBool("Modifiers", "bEnableAmmoReq", base.GetBool("Modifiers", "bEnableAmmoReq", false));
        config.bAmmoReqAlwaysActive = doc.GetBool("Modifiers", "bAmmoReqAlwaysActive", base.GetBool("Modifiers", "bAmmoReqAlwaysActive", false));
        config.bEnableCustomAmmoReq = doc.GetBool("Modifiers", "bEnableCustomAmmoReq", base.GetBool("Modifiers", "bEnableCustomAmmoReq", false));
        config.bAmmoReqCompensation = doc.GetBool("Modifiers", "bAmmoReqCompensation", base.GetBool("Modifiers", "bAmmoReqCompensation", false));
        config.iReq_AmmoBase = static_cast<int>(std::clamp<std::int64_t>(doc.GetInt("Requirements", "iReq_AmmoBase", base.GetInt("Requirements", "iReq_AmmoBase", 0)), 0, 10));
        config.bHeavyGunnerReduction = doc.GetBool("Reductions", "bHeavyGunnerReduction", base.GetBool("Reductions", "bHeavyGunnerReduction", false));
        config.bGatedSprint = doc.GetBool("Movement", "bGatedSprint", base.GetBool("Movement", "bGatedSprint", false));
        config.bGatedRun = doc.GetBool("Movement", "bGatedRun", base.GetBool("Movement", "bGatedRun", false));
        config.iGatedThreshold = static_cast<int>(std::clamp<std::int64_t>(doc.GetInt("Movement", "iGatedThreshold", base.GetInt("Movement", "iGatedThreshold", 0)), 0, 10));
        config.bPASoftGateEnabled = doc.GetBool("PowerArmor", "bPASoftGateEnabled", base.GetBool("PowerArmor", "bPASoftGateEnabled", false));
        config.iPenaltyMode = static_cast<int>(std::clamp<std::int64_t>(doc.GetInt("PowerArmor", "iPenaltyMode", base.GetInt("PowerArmor", "iPenaltyMode", 0)), 0, 1));
        config.bCardText = doc.GetBool("UI", "bCardText", false);
        config.bShowUI = doc.GetBool("UI", "bShowUI", base.GetBool("UI", "bShowUI", false));
        config.iUIDamageDisplayMode = static_cast<int>(std::clamp<std::int64_t>(doc.GetInt("UI", "iUIDamageDisplayMode", base.GetInt("UI", "iUIDamageDisplayMode", 0)), 0, 2));
        config.fSkillDamageBase = bounded("Penalties", "fSkillDamageBase", 0.1, 2.0);
        config.fSkillDamageMax = bounded("Penalties", "fSkillDamageMax", 0.5, 3.0);
        config.fSwayDynCoef = bounded("Penalties", "fSwayDynCoef", -2.0, 5.0);
        config.fSpreadDynCoef = bounded("Penalties", "fSpreadDynCoef", -2.0, 5.0);
        config.fMeleeStrPenaltyMult = bounded("Penalties", "fMeleeStrPenaltyMult", 0.0, 2.0);
        config.fGunDamageDynCoef = bounded("Penalties", "fGunDamageDynCoef", -2.0, 2.0);
        config.fThrownDamageDynCoef = bounded("Penalties", "fThrownDamageDynCoef", -2.0, 2.0);
        config.fVATSAccuracyDynCoef = bounded("Penalties", "fVATSAccuracyDynCoef", -2.0, 2.0);
        config.fMeleeSkillPenaltyMult = bounded("Penalties", "fMeleeSkillPenaltyMult", -2.0, 2.0);
        config.fDamageMinLimit = bounded("Penalties", "fDamageMinLimit", 0.01, 1.0);
    }

    void Register()
    {
        if (!page.rows.empty()) return;
        L10n::Load();
        page.active = options[0].group;
        page.Refresh();
        if (!fusionui::Register(page, {.name = "WRFSettings", .settings = true, .settingsLabel = "$WRF_DisplayName",
                .settingsCategory = "wushen", .settingsVersion = "2.0.0", .settingsReset = [] { page.Apply(true); }})) {
            REX::ERROR("[WRF] Fusion settings registration failed");
            page.rows.clear();
            return;
        }
        RegisterBackup();
        static std::atomic_uint32_t indexed{};
        const auto rebuild = [] {
            const auto current = fusionframework::translations::detail::FrameworkGeneration();
            std::vector<fusionui::SettingsEntry> index;
            index.push_back({L10n::T("$WRF_DisplayName"), {}, {}, {}});
            for (const auto& o : options)
                index.push_back({L10n::T(o.label), L10n::T(o.group), L10n::T(o.help), std::string("@") + o.group});
            fusionui::SetSettingsIndex(page, index);
            indexed.store(current);
            REX::INFO("[WRF] Fusion settings indexed: language={} generation={} rows={}",
                fusionframework::translations::ActiveLanguage(), current, index.size() - 1);
        };
        rebuild();
        // Global search can run while another mod owns the settings window.
        fusionframework::task::Every(std::chrono::milliseconds{250}, [] {
            return indexed.load() != fusionframework::translations::detail::FrameworkGeneration();
        }, rebuild);
    }
}
