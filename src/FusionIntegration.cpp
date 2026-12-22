#include "pch.h"
#include "FusionIntegration.h"
#include "Config.h"
#include "FusionSettings.h"
#include "Mechanics.h"
#include "Translation.h"

#include <fusionhud/Provider.h>
#include <fusionframework/Damage.h>
#include <array>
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

    static bool ReadRequirements(RE::TESBoundObject* object,
        RE::ExtraDataList* extra, int* levels, unsigned* unmet, void (*sink)(void*, const char*, const char*, bool), void* context) noexcept
    {
        try {
            auto* player = RE::PlayerCharacter::GetSingleton();
            if (!player || !object || !levels || !unmet) return false;
            std::shared_lock lock(settings);
            auto* cfg = Config::GetSingleton();
            if (!ready || !cfg->bModEnabled || !cfg->bShowUI) return false;
            auto* weapon = object->As<RE::TESObjectWEAP>();
            if (!weapon) return false;
            auto* entry = extra ? extra->GetByType<RE::ExtraInstanceData>() : nullptr;
            auto* instance = entry ? entry->data.get() : nullptr;
            const auto skill = Mechanics::GetSkillRequirement(player, weapon, instance);
            const auto strength = Mechanics::CalculateRequirement(player, weapon, instance);
            levels[0] = skill.hasReq ? int(skill.reqValue) : -1;
            levels[1] = strength > 0 ? int(strength) : -1;
            *unmet = (skill.hasReq && skill.deficit > 0 ? 1u : 0u) |
                (strength > 0 && Mechanics::GetStrengthDeficit(player, weapon, instance) > 0 ? 2u : 0u);
            if (sink) sink(context, skill.name.c_str(), skill.icon.c_str(), cfg->bCardText);
            return skill.hasReq || strength > 0;
        } catch (...) { return false; }
    }

    static void InspectRequirements(void*, const FUSIONHUD_InspectSubject* subject,
        FUSIONHUD_InspectItem*, FUSIONHUD_InspectEffectSink* effects) noexcept
    {
        if (!subject || !FUSIONHUD_HAS(FUSIONHUD_InspectSubject, subject, workbench) ||
            subject->workbench || !effects || !effects->add) return;
        try {
            struct Labels { std::string skill; bool full = false; } labels;
            int levels[2]{};
            unsigned unmet = 0;
            auto* object = static_cast<RE::TESBoundObject*>(const_cast<void*>(subject->object));
            auto* extra = static_cast<RE::ExtraDataList*>(const_cast<void*>(subject->extra));
            if (!ReadRequirements(object, extra, levels, &unmet,
                [](void* context, const char* name, const char*, bool full) {
                    *static_cast<Labels*>(context) = { name, full };
                }, &labels)) return;

            const bool cn = fusionframework::translations::ActiveLanguage().starts_with("zh");
            std::string text = cn ? "需求 " : "Requires ";
            if (levels[0] >= 0) {
                text += labels.full && !labels.skill.empty() ? labels.skill : (cn ? "技能" : "SKL");
                text += " " + std::to_string(levels[0]);
                if (unmet & 1u) text += " (!)";
            }
            if (levels[1] >= 0) {
                if (levels[0] >= 0) text += " / ";
                text += labels.full ? (cn ? "力量 " : "Strength ") : "STR ";
                text += std::to_string(levels[1]);
                if (unmet & 2u) text += " (!)";
            }
            const FUSIONHUD_InspectEffect effect{ sizeof(FUSIONHUD_InspectEffect), "WRF.Requirements", text.c_str(), 0 };
            effects->add(effects->host, &effect);
        } catch (...) { REX::ERROR("[WRF] Failed to format requirements"); }
    }

    extern "C" __declspec(dllexport) bool WRF_CardRequirementsV1(RE::TESBoundObject* object,
        RE::ExtraDataList* extra, int* levels, unsigned* unmet) noexcept
    {
        return ReadRequirements(object, extra, levels, unmet, nullptr, nullptr);
    }

    extern "C" __declspec(dllexport) bool WRF_CardRequirementsV2(RE::TESBoundObject* object,
        RE::ExtraDataList* extra, int* levels, unsigned* unmet,
        void (*sink)(void*, const char*, const char*, bool), void* context) noexcept
    {
        return ReadRequirements(object, extra, levels, unmet, sink, context);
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
        const bool registered = host && host->registerProvider && host->registerProvider(&provider);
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
