#pragma once
#include "pch.h"
#include <fusionframework/Translations.h>

namespace WRF::L10n
{
    inline void Load()
    {
        const auto language = fusionframework::translations::ActiveLanguage();
        fusionframework::translations::Load("WRF_Fusion", language == "zhhans" ? "cn" : language);
    }

    inline std::string T(std::string_view key)
    {
        if (key.empty() || key.front() != '$') return std::string{key};
        if (key == "$WRF_CardText" || key == "$WRF_CardTextHelp") {
            const bool cn = fusionframework::translations::ActiveLanguage().starts_with("zh");
            if (key == "$WRF_CardText") return fusionframework::translations::Text(key, cn ? "非 Pip-Boy 菜单显示需求全称" : "Full requirement labels outside the Pip-Boy");
            return fusionframework::translations::Text(key, cn ? "开启时显示完整名称，关闭时优先显示图标。技能和力量分别标记是否达标。" : "Show full names instead of icons. Skill and Strength are coloured separately to indicate whether each requirement is met.");
        }
        return fusionframework::translations::Text(key, key);
    }

    inline std::string T(const char* key)
    {
        return key ? T(std::string_view{key}) : std::string{};
    }

    inline void Notify(const char* message, const char* sound, bool throttle, bool warning)
    {
        if (message && *message == '$') {
            const auto text = T(message);
            RE::SendHUDMessage::ShowHUDMessage(text.c_str(), sound, throttle, warning);
            return;
        }
        RE::SendHUDMessage::ShowHUDMessage(message, sound, throttle, warning);
    }
}
