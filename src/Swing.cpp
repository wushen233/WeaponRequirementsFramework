#include "pch.h"
#include "Swing.h"
#include "SwingRules.h"
#include <RE/H/hkbClipGenerator.h>
#include <RE/B/BSAnimationGraphManager.h>
#include <atomic>
#include <array>
#include <cstring>

namespace WRF::Swing
{
    namespace
    {
        std::array<std::atomic<const void*>, 4> characters{};
        std::array<std::atomic<const void*>, 4> roots{};
        std::atomic<float> speed{1.0f};
        using Update = void (*)(RE::hkbClipGenerator*, const void*, float);
        Update previous{};

        const void* PointerAt(const void* object, std::size_t offset)
        {
            const void* value{};
            if (object) std::memcpy(&value, static_cast<const std::byte*>(object) + offset, sizeof(value));
            return value;
        }

        bool IsPlayerClip(RE::hkbClipGenerator* clip, const void* context)
        {
            const auto character = PointerAt(context, 0);
            const auto graph = PointerAt(context, 0x08);
            const auto nodeGraph = PointerAt(clip->m_nodeInfo, 0x10);
            for (std::size_t i = 0; i < roots.size(); ++i) {
                if (character && characters[i].load(std::memory_order_relaxed) == character) return true;
                const auto root = roots[i].load(std::memory_order_relaxed);
                if (root && (root == graph || root == nodeGraph)) return true;
            }
            return false;
        }

        void UpdateClip(RE::hkbClipGenerator* clip, const void* context, float delta)
        {
            const float ratio = speed.load(std::memory_order_relaxed);
            if (ratio < 1.0f && delta > 0 && clip) {
                const auto name = clip->m_animationName.c_str();
                if (name && Matches(name) && IsPlayerClip(clip, context)) delta *= ratio;
            }
            previous(clip, context, delta);
        }
    }

    void Install()
    {
        if (previous) return;
        REL::Relocation<std::uintptr_t> table{ RE::VTABLE::hkbClipGenerator[0] };
        const auto locator = reinterpret_cast<const std::uint32_t* const*>(table.address())[-1];
        const auto base = REX::FModule::GetExecutingModule().GetBaseAddress();
        if (!locator || locator[0] != 1 || base + locator[3] != REL::Relocation<std::uintptr_t>{RE::RTTI::hkbClipGenerator}.address()) {
            REX::ERROR("[WRF] clip RTTI mismatch, swing scaling disabled");
            return;
        }
        constexpr std::size_t slot = 8;
        previous = reinterpret_cast<Update const*>(table.address())[slot];
        if (!previous) return;
        table.write_vfunc(slot, UpdateClip);
    }

    void Reset()
    {
        speed.store(1.0f);
        for (auto& slot : characters) slot.store(nullptr);
        for (auto& slot : roots) slot.store(nullptr);
    }

    void Configure(int category, float deficit, float coefficient)
    {
        speed.store(Scale(category, deficit, coefficient));
    }

    void UpdatePlayer(RE::PlayerCharacter* player)
    {
        if (speed.load() >= 1.0f || !previous) return;
        RE::BSTSmartPointer<RE::BSAnimationGraphManager> manager;
        std::array<const void*, 4> current{}, graphs{};
        if (player && player->GetAnimationGraphManagerImpl(manager) && manager) {
            RE::BSAutoLock guard{ manager->updateLock };
            const auto count = std::min(current.size(), static_cast<std::size_t>(manager->graph.size()));
            for (std::uint32_t i = 0; i < count; ++i) {
                // hkbContext starts with the character embedded in BShkbAnimationGraph.
                if (auto graph = manager->graph[i].get()) {
                    graphs[i] = PointerAt(graph, 0x378);
                    current[i] = reinterpret_cast<const std::byte*>(graph) + 0x1C8;
                }
            }
        }
        for (std::size_t i = 0; i < current.size(); ++i) {
            roots[i].store(graphs[i], std::memory_order_relaxed);
            characters[i].store(current[i], std::memory_order_relaxed);
        }
    }
}
