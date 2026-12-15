#pragma once
namespace RE { class PlayerCharacter; }

namespace WRF::Swing
{
    void Install();
    void Reset();
    void Configure(int category, float deficit, float coefficient);
    void UpdatePlayer(RE::PlayerCharacter* player);
}
