#include "pch.h"
#include "FusionIntegration.h"
#include "RequirementRows.h"
#include "Config.h"
#include "FusionSettings.h"
#include "Mechanics.h"
#include "Translation.h"

#include <fusionhud/Provider.h>
#include <fusionframework/Damage.h>
#include <array>
#include <atomic>
#include <cmath>
#include <shared_mutex>

namespace WRF::Fusion
{
    namespace
    {
        std::shared_mutex settings;
        bool ready = false;

        float SkillFactor(RE::Actor* actor, RE::TESObjectWEAP* weapon, RE::TBO_InstanceData* instance) noexcept
        {
            if (!weapon || !actor || actor != RE::PlayerCharacter::GetSingleton()) return 1.0f;
            try {
                std::shared_lock lock(settings);
                if (!ready || !Config::GetSingleton()->bModEnabled) return 1.0f;
                const auto factor = Mechanics::CalculateDamageMults(actor, weapon, instance).skillMult;
                return std::isfinite(factor) && factor >= 0 ? factor : 1.0f;
            } catch (...) {
                return 1.0f;
            }
        }

        float HitFactor(const RE::HitData& hit, RE::Actor* actor) noexcept
        {
            if (!hit.weapon.object || hit.flags.any(RE::HitData::Flag::kExplosion)) return 1.0f;
            return SkillFactor(actor, hit.weapon.object->As<RE::TESObjectWEAP>(), hit.weapon.instanceData.get());
        }

        float Physical(const RE::HitData& hit)
        {
            auto actor = hit.aggressor.get();
            return HitFactor(hit, actor.get());
        }

        float Typed(const RE::HitData& hit, const RE::BGSDamageType&, std::uint32_t, RE::Actor* actor)
        {
            return HitFactor(hit, actor);
        }

        float Explosion(const fusionframework::damage::HealthHit& hit) noexcept
        {
            if (!(hit.flags & static_cast<std::uint32_t>(RE::HitData::Flag::kExplosion))) return hit.amount;
            return hit.amount * SkillFactor(hit.aggressor, const_cast<RE::TESObjectWEAP*>(hit.weapon),
                const_cast<RE::TBO_InstanceData*>(hit.weaponInstance));
        }

        float ConditionFactor(RE::TESBoundObject* object, RE::ExtraDataList* extra)
        {
            using Factor = float (*)(RE::TESBoundObject*, RE::ExtraDataList*) noexcept;
            static const auto factor = []() -> Factor {
                auto module = GetModuleHandleW(L"ConditionSystemFramework.dll");
                auto fn = module ? reinterpret_cast<Factor>(GetProcAddress(module, "CSF_CardConditionFactorV1")) : nullptr;
                if (module && !fn) REX::WARN("[WRF] CSF lacks card damage support. Update CSF for combined previews.");
                return fn;
            }();
            return factor ? factor(object, extra) : 1.f;
        }
    }

    static void InspectRequirements(void*, const FUSIONHUD_InspectSubject* subject,
        FUSIONHUD_InspectItem*, FUSIONHUD_InspectEffectSink*) noexcept
    {
        if (!subject || !FUSIONHUD_HAS(FUSIONHUD_InspectSubject, subject, object) || !subject->object) return;
        const auto* sink = RequirementSink(subject);
        if (!sink) {
            static std::atomic_flag warned{};
            if (!warned.test_and_set())
                REX::WARN("[WRF] No compatible requirement row sink on this inspect card (subject bytes={}). "
                    "Use a Fusion HUD build with requirement rows v1 for non-Pip-Boy cards.", subject->size);
            return;
        }
        static std::atomic_flag reported{};
        if (!reported.test_and_set())
            REX::INFO("[WRF] Fusion HUD requirement rows v1 detected. Workbench preview field={}",
                FUSIONHUD_HAS(FUSIONHUD_InspectSubject, subject, previewInstance));
        try {
            auto* object = static_cast<RE::TESBoundObject*>(const_cast<void*>(subject->object));
            auto* weapon = object->As<RE::TESObjectWEAP>();
            auto* player = RE::PlayerCharacter::GetSingleton();
            if (!player || !weapon) return;

            std::shared_lock lock(settings);
            const auto* cfg = Config::GetSingleton();
            if (!ready || !cfg->bModEnabled || !cfg->bShowUI) return;
            auto* extra = static_cast<RE::ExtraDataList*>(const_cast<void*>(subject->extra));
            auto* entry = extra ? extra->GetByType<RE::ExtraInstanceData>() : nullptr;
            auto* instance = entry ? entry->data.get() : nullptr;
            if (subject->workbench && FUSIONHUD_HAS(FUSIONHUD_InspectSubject, subject, previewInstance) && subject->previewInstance)
                instance = static_cast<RE::TBO_InstanceData*>(const_cast<void*>(subject->previewInstance));
            const auto skill = Mechanics::GetSkillRequirement(player, weapon, instance);
            const auto strength = Mechanics::CalculateRequirement(player, weapon, instance);
            if (!skill.hasReq && !(strength > 0)) return;

            RequirementData data{{skill.hasReq ? int(skill.reqValue) : -1, strength > 0 ? int(strength) : -1},
                              {skill.hasReq && skill.deficit > 0,
                               strength > 0 && Mechanics::GetStrengthDeficit(player, weapon, instance) > 0},
                              skill.name, skill.icon, cfg->bCardText};
            lock.unlock();

            const bool cn = fusionframework::translations::ActiveLanguage().starts_with("zh");
            if (data.skill.empty()) data.skill = cn ? "技能" : "SKL";
            const auto* values = RE::ActorValue::GetSingleton();
            const char* name = values && values->strength ? values->strength->GetFullName() : nullptr;
            PublishRequirements(*sink, data, L10n::T("$WRF_Requires"), name && *name ? name : (cn ? "力量" : "Strength"));
        } catch (...) { REX::ERROR("[WRF] Failed to publish requirements"); }
    }

    extern "C" __declspec(dllexport) float WRF_CardSkillFactorV1(RE::TESBoundObject* object,
        RE::ExtraDataList* extra, std::uint32_t equipped) noexcept
    {
        try {
            auto* weapon = object ? object->As<RE::TESObjectWEAP>() : nullptr;
            if (!weapon) return 1.f;
            {
                std::shared_lock lock(settings);
                const auto* cfg = Config::GetSingleton();
                if (!ready || !cfg->bShowUI || (cfg->iUIDamageDisplayMode == 2 && !equipped)) return 1.f;
            }
            auto* entry = extra ? extra->GetByType<RE::ExtraInstanceData>() : nullptr;
            return SkillFactor(RE::PlayerCharacter::GetSingleton(), weapon, entry ? entry->data.get() : nullptr);
        } catch (...) {
            return 1.f;
        }
    }

    namespace
    {
        class Requirements final : public Scaleform::GFx::FunctionHandler
        {
            void Call(const Params& params) override
            {
                using Value = Scaleform::GFx::Value;
                if (!params.retVal || !params.movie) return;
                *params.retVal = Value();
                try {
                    const auto* host = fusionhud::FindHost();
                    FUSIONHUD_PipboySelection selected{ sizeof(selected) };
                    if (!host || !FUSIONHUD_HAS(FUSIONHUD_Api, host, pipboySelection) ||
                        !host->pipboySelection || !host->pipboySelection(&selected) || !selected.object) return;
                    auto* object = static_cast<RE::TESBoundObject*>(const_cast<void*>(selected.object));
                    auto* weapon = object->As<RE::TESObjectWEAP>();
                    auto* player = RE::PlayerCharacter::GetSingleton();
                    if (!player) return;
                    Value result;
                    params.movie->CreateObject(&result);
                    Value cells;
                    params.movie->CreateArray(&cells);
                    auto append = [&](const char* icon, int level, bool unmet) {
                        Value cell;
                        params.movie->CreateObject(&cell);
                        cell.SetMember("tag", Value(icon));
                        cell.SetMember("level", Value(double(level)));
                        cell.SetMember("unmet", Value(unmet));
                        cells.PushBack(cell);
                    };
                    if (!weapon) {
                        if (!object->As<RE::TESAmmo>()) return;
                        std::shared_lock lock(settings);
                        const auto* cfg = Config::GetSingleton();
                        if (!ready || !cfg->bModEnabled || !cfg->bShowUI || !cfg->bEnableAmmoReq) return;
                        const auto level = Mechanics::GetAmmoRequirement(object);
                        lock.unlock();
                        if (level < 0) return;
                        append("[Unarmed]", level, false);
                        result.SetMember("cells", cells);
                        *params.retVal = result;
                        return;
                    }
                    if (!player->inventoryList) return;
                    RE::BSTSmartPointer<RE::ExtraDataList> held;
                    std::array<float, 6> base{};
                    bool equipped = false;
                    {
                        RE::BSAutoReadLock guard{player->inventoryList->rwLock};
                        auto& items = player->inventoryList->data;
                        auto item = std::find_if(items.begin(), items.end(), [object](const auto& it) { return it.object == object; });
                        if (item == items.end()) return;
                        auto* stack = item->stackData.get();
                        for (auto i = selected.stackIndex; stack && i; --i) stack = stack->nextStack.get();
                        if (!stack || stack->extra.get() != selected.extra) return;
                        held = stack->extra;
                        equipped = stack->IsEquipped();
                        RE::BSScrapArray<RE::BSTTuple<std::uint32_t, float>> parts;
                        RE::PipboyInventoryUtils::FillDamageTypeInfo(*item, stack, parts);
                        for (const auto& part : parts)
                            if (part.first && part.first <= base.size() && std::isfinite(part.second) && part.second > 0)
                                base[part.first - 1] += part.second;
                    }
                    auto* extra = held.get();
                    const float condition = ConditionFactor(object, extra);
                    const float skillFactor = WRF_CardSkillFactorV1(object, extra, equipped);
                    const float factor = condition * skillFactor;
                    Value damage;
                    params.movie->CreateArray(&damage);
                    for (float value : base)
                        damage.PushBack(Value(value > 0 && std::isfinite(value * factor) ?
                            std::round(static_cast<double>(value * factor)) : -1.0));
                    result.SetMember("damage", damage);
                    result.SetMember("factor", Value(double(factor)));
                    *params.retVal = result;
                    auto* entry = extra ? extra->GetByType<RE::ExtraInstanceData>() : nullptr;
                    auto* instance = entry ? entry->data.get() : nullptr;
                    std::shared_lock lock(settings);
                    auto* cfg = Config::GetSingleton();
                    if (!ready || !cfg->bModEnabled || !cfg->bShowUI) return;
                    const auto skill = Mechanics::GetSkillRequirement(player, weapon, instance);
                    const auto strength = Mechanics::CalculateRequirement(player, weapon, instance);
                    const bool missing = strength > 0 && Mechanics::GetStrengthDeficit(player, weapon, instance) > 0;
                    lock.unlock();
                    if (!skill.hasReq && !(strength > 0)) return;
                    if (skill.hasReq) append(skill.icon.c_str(), skill.reqValue, skill.deficit > 0);
                    if (strength > 0) append("[Unarmed]", static_cast<int>(strength), missing);
                    result.SetMember("cells", cells);
                } catch (...) {
                    REX::WARN("[WRF] Could not read requirements for the selected stack.");
                }
            }
        } requirements;
    }

    void Register()
    {
        using namespace fusionframework::damage;
        static const bool physical = AddHitModifier(110, Physical);
        static const bool typed = AddTypedModifier(110, Typed);
        static const bool explosion = AddHealthModifier(110, Explosion);
        REX::INFO("[WRF] Fusion damage physical={} typed={} explosion={}", physical, typed, explosion);
    }

    void Initialize()
    {
        std::unique_lock lock(settings);
        Config::GetSingleton()->LoadAllSettings();
        Config::GetSingleton()->LoadForms();
        ready = true;
        lock.unlock();

        static const auto provider = [] {
            FUSIONHUD_Provider value{};
            value.size = sizeof(value);
            value.name = "WRF.Requirements";
            value.inspectItem = InspectRequirements;
            return value;
        }();
        const auto* host = fusionhud::FindHost();
        if (!host || !host->registerProvider) {
            REX::WARN("[WRF] Fusion HUD provider API unavailable or incompatible. Non-Pip-Boy requirement cards disabled.");
            return;
        }
        REX::INFO("[WRF] Fusion HUD ABI={} bytes={} pipboySelection={}", host->abiVersion, host->size, host->pipboySelection != nullptr);
        if (!host->pipboySelection)
            REX::WARN("[WRF] Fusion HUD Pip-Boy selection API unavailable. Selected stack details may be missing.");
        const bool registered = host->registerProvider(&provider);
        if (!registered) REX::WARN("[WRF] Fusion HUD rejected WRF.Requirements");
        REX::INFO("[WRF] Fusion HUD requirement cards registered={}", registered);
    }

    void ReloadSettings()
    {
        std::unique_lock lock(settings);
        if (ready) FusionSettings::Read(*Config::GetSingleton());
    }

    void BindCard()
    {
        using Value = Scaleform::GFx::Value;
        auto* ui = RE::UI::GetSingleton();
        auto menu = ui ? ui->GetMenu<RE::PipboyMenu>() : nullptr;
        Value code, callback;
        if (!menu || !menu->uiMovie || !menu->uiMovie->GetVariable(&code, "root.FusionHUD") || !code.IsObject()) {
            REX::WARN("[WRF] Pip-Boy FusionHUD object unavailable.");
            return;
        }
        menu->uiMovie->CreateFunction(&callback, &requirements);
        REX::INFO("[WRF] Fusion HUD card binding={} callback=itemRequirements", code.SetMember("itemRequirements", callback));
    }
}
