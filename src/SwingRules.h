#pragma once
#include <algorithm>
#include <string_view>

namespace WRF::Swing
{
    constexpr float Scale(int category, float deficit, float coefficient)
    {
        if ((category != 1 && category != 2) || !(deficit > 0 && coefficient > 0)) return 1.0f;
        return 1.0f / (1.0f + std::min(1.0f, deficit * coefficient));
    }

    constexpr bool Matches(std::string_view path)
    {
        constexpr std::string_view folders[] = {
            "1hm", "1hmshort", "2hm", "2hmwide", "board", "h2h", "boxingglove",
            "deathclawgauntlet", "knuckles", "powerfist"
        };
        constexpr std::string_view swings[] = {
            "attacka", "attackb", "attackstandinga", "attackstandingb", "attackstandingpower",
            "attackpowerstanding", "attackforwarda", "attackforwardb", "attackforwardpower",
            "attackbackwarda", "attackbackwardb", "attackbackwardpowerfromrunning",
            "attacklefta", "attackleftb", "attackleftpowerfromrunning",
            "attackrighta", "attackrightb", "attackrightpowerfromrunning", "attacksprinting"
        };
        const auto equal = [](std::string_view text, std::string_view lower) {
            return text.size() == lower.size() && std::equal(text.begin(), text.end(), lower.begin(),
                [](char a, char b) { return (a >= 'A' && a <= 'Z' ? a + 32 : a) == b; });
        };
        const auto slash = path.find_last_of("\\/");
        const auto parent = path.substr(0, slash);
        const auto folder = parent.substr(parent.find_last_of("\\/") + 1);
        const auto file = slash == path.npos ? path : path.substr(slash + 1);
        const auto dot = file.rfind('.');
        const auto ext = dot == file.npos ? std::string_view{} : file.substr(dot);
        if (!ext.empty() && !equal(ext, ".hkx") && !equal(ext, ".hkt")) return false;
        const auto stem = file.substr(0, dot);
        return (slash == path.npos || std::ranges::any_of(folders, [&](auto f) { return equal(folder, f); })) &&
               std::ranges::any_of(swings, [&](auto s) { return equal(stem, s); });
    }
}
