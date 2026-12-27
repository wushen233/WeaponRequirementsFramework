#include "pch.h"
#include "Config.h"
#include "Mechanics.h"
#include <fusionframework/Require.h>
#include "FusionIntegration.h"
#include "FusionSettings.h"
#include "ClassificationManager.h"

namespace WRF {
    bool IsModEnabled(std::monostate) { return Config::GetSingleton()->bModEnabled; }
    float GetEquippedTotalRequirement(std::monostate, RE::Actor* a_actor) {
        const auto selected = Mechanics::GetEquippedMainWeapon(a_actor);
        return selected.weapon ? Mechanics::CalculateRequirement(a_actor, selected.weapon, selected.instance.get(), true) : 0.0f;
    }
    float GetEquippedBaseRequirement(std::monostate, RE::Actor* a_actor) {
        const auto selected = Mechanics::GetEquippedMainWeapon(a_actor);
        return selected.weapon ? Mechanics::CalculateRequirement(a_actor, selected.weapon, selected.instance.get(), false) : 0.0f;
    }
    std::int32_t GetAmmoRequirementValue(std::monostate, RE::TESForm* a_ammo) { return Mechanics::GetAmmoRequirement(a_ammo); }
    float GetActorStrengthDeficit(std::monostate, RE::Actor* a_actor) { return Mechanics::GetStrengthDeficit(a_actor); }
    bool IsEquippedHeavyWeapon(std::monostate, RE::Actor* a_actor) {
        const auto selected = Mechanics::GetEquippedMainWeapon(a_actor);
        return selected.weapon ? Mechanics::IsHeavyWeapon(selected.weapon, selected.instance.get()) : false;
    }
    std::int32_t GetEquippedPAWeaponState(std::monostate, RE::Actor* a_actor) {
        const auto selected = Mechanics::GetEquippedMainWeapon(a_actor);
        return selected.weapon ? Mechanics::GetPAWeaponState(selected.weapon, selected.instance.get()) : 0;
    }

    bool RegisterPapyrus(RE::BSScript::IVirtualMachine* vm) {
        const char* cls = "WRF_Native";
        vm->BindNativeMethod(cls, "IsModEnabled", IsModEnabled);
        vm->BindNativeMethod(cls, "GetEquippedTotalRequirement", GetEquippedTotalRequirement);
        vm->BindNativeMethod(cls, "GetEquippedBaseRequirement", GetEquippedBaseRequirement);
        vm->BindNativeMethod(cls, "GetAmmoRequirementValue", GetAmmoRequirementValue);
        vm->BindNativeMethod(cls, "GetActorStrengthDeficit", GetActorStrengthDeficit);
        vm->BindNativeMethod(cls, "IsEquippedHeavyWeapon", IsEquippedHeavyWeapon);
        vm->BindNativeMethod(cls, "GetEquippedPAWeaponState", GetEquippedPAWeaponState);
        return true;
    }

    class PipboyWatcher : public RE::BSTEventSink<RE::MenuOpenCloseEvent> {
    public:
        static PipboyWatcher* GetSingleton() { static PipboyWatcher s; return &s; }
        RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent& e, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override {
            if (e.opening && e.menuName == "PipboyMenu") {
                if (auto task = F4SE::GetTaskInterface()) task->AddTask(Fusion::BindCard);
            }
            return RE::BSEventNotifyControl::kContinue;
        }
    };
}

static bool g_hooksInstalled = false;
static bool g_gameDataInitialized = false;
static bool g_gameDataInitQueued = false;

void OnF4SEMessage(F4SE::MessagingInterface::Message* a_msg) {
    if (!a_msg) return;

    auto initializeGameData = []() {
        if (g_gameDataInitialized) return;

        REX::INFO("[WRF] Deferred game-data initialization begin.");
        WRF::Classification::Load();
        WRF::Fusion::Initialize();
        WRF::Mechanics::WatchStrength();
        if (auto ui = RE::UI::GetSingleton()) {
            ui->GetEventSource<RE::MenuOpenCloseEvent>()->RegisterSink(WRF::PipboyWatcher::GetSingleton());
        }
        g_gameDataInitialized = true;
        REX::INFO("[WRF] Deferred game-data initialization end.");
        WRF::Mechanics::QueuePostLoadRefresh();
    };

    auto queueGameDataInitialization = [&]() {
        if (g_gameDataInitialized || g_gameDataInitQueued) return;
        auto task = F4SE::GetTaskInterface();
        if (!task) {
            REX::ERROR("[WRF] Task interface unavailable; deferred initialization was not queued.");
            return;
        }

        g_gameDataInitQueued = true;
        task->AddTask([initializeGameData]() {
            g_gameDataInitQueued = false;
            initializeGameData();
        });
        REX::INFO("[WRF] Deferred game-data initialization queued.");
    };

    const auto registerFusion = [] {
        WRF::FusionSettings::Register();
        static const bool registered = [] { WRF::Fusion::Register(); return true; }();
    };

    if (a_msg->type == F4SE::MessagingInterface::kGameDataReady) {
        if (!a_msg->data) return;
        registerFusion();
        // DataHandler's file array can still be changing here. Do not resolve
        // plugin-backed forms or MSF identifiers from this callback.
        REX::INFO("[WRF] GameDataReady observed; waiting for GameLoaded task boundary.");
    }
    else if (a_msg->type == F4SE::MessagingInterface::kGameLoaded) {
        // Queue after this message returns so TESDataHandler::files is stable.
        registerFusion();
        queueGameDataInitialization();
    }
    else if (a_msg->type == F4SE::MessagingInterface::kPostLoadGame || a_msg->type == F4SE::MessagingInterface::kNewGame) {
        if (!g_hooksInstalled) {
            WRF::Mechanics::InstallHooks();
            g_hooksInstalled = true;
        }
        if (g_gameDataInitialized) {
            WRF::Mechanics::QueuePostLoadRefresh();
        }
    }
}

namespace OGSupport {
    static F4SE::Impl::F4SEInterface RestoreLoadInterface;
    [[nodiscard]] inline static const char* F4SEAPI F4SEGetSaveFolderName() noexcept { return "Fallout4"; }
    void Init(const F4SE::LoadInterface* a_f4se) {
        if (a_f4se->RuntimeVersion() <= F4SE::RUNTIME_1_10_163) {
            memcpy(&RestoreLoadInterface, a_f4se, 48);
            (((F4SE::Impl::F4SEInterface*)(&RestoreLoadInterface))->GetSaveFolderName) = F4SEGetSaveFolderName;
            F4SE::Init((const F4SE::LoadInterface*)(&RestoreLoadInterface));
        }
        else F4SE::Init(a_f4se);
    }
}

extern "C" __declspec(dllexport) bool F4SEAPI F4SEPlugin_Query(const F4SE::QueryInterface* a_f4se, F4SE::PluginInfo* a_info) {
    if (!a_f4se || !a_info) return false;
    a_info->infoVersion = F4SE::PluginInfo::kVersion;
    a_info->name = PLUGIN_NAME;
    a_info->version = PLUGIN_VERSION_MAJOR;
    if (a_f4se->IsEditor()) return false;
    return true;
}

extern "C" __declspec(dllexport) bool F4SEAPI F4SEPlugin_Load(const F4SE::LoadInterface* a_f4se) {
    static std::once_flag once;
    std::call_once(once, [&]() {
        OGSupport::Init(a_f4se);
        if (!fusionframework::require::Check(PLUGIN_NAME, {fusionframework::require::kFramework}).empty()) return;
        static_assert(FUSIONFRAMEWORK_VERSION_MAJOR == 4, "Use the Fusion Framework 4.x SDK");
        REX::INFO("[WRF] Fusion Framework 4.x version and imported functions verified.");
        REL::GetTrampoline().create(128);

        if (auto msg = F4SE::GetMessagingInterface()) {
            msg->RegisterListener(OnF4SEMessage);
            REX::INFO("[WRF] F4SE message listener registered.");
        }

        if (auto pap = F4SE::GetPapyrusInterface()) {
            pap->Register(WRF::RegisterPapyrus);
        }
        });
    return true;
}
