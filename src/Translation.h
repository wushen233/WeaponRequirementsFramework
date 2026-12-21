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
            if (key == "$WRF_CardText") return fusionframework::translations::Text(key, cn ? "非 Pip-Boy 菜单显示需求文字" : "Text requirements outside the Pip-Boy");
            return fusionframework::translations::Text(key, cn ? "在容器、交易和检视中显示技能或辅助能力名称及力量。关闭时显示图标和数值。" : "Show skill or perk names and Strength in containers, trade and inspection. Disable for icons.");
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
