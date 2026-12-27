#pragma once
#include <fusionhud/Abi.h>
#ifndef FUSIONHUD_REQUIREMENT_ROWS_V1
#error "Fusion HUD requirement rows v1 SDK required. Set FUSIONHUD_DIR to the integration SDK."
#endif
#include <array>
#include <string>
#include <string_view>

namespace WRF::Fusion
{
    inline const char* RequirementGlyph(std::string_view tag)
    {
        if (tag.starts_with('[') && tag.ends_with(']')) tag = tag.substr(1, tag.size() - 2);
        if (tag == "Pistol") return "fhg:pistol";
        if (tag == "Unarmed") return "fhg:fist";
        if (tag == "Minigun") return "fhg:rocket";
        if (tag == "Energy") return "fhg:bolt";
        if (tag == "Melee") return "fhg:sledge";
        if (tag == "Grenade") return "fhg:grenade";
        if (tag == "Automatic" || tag == "Rifle" || tag == "Shotgun" || tag == "Sniper") return "fhg:rifle";
        return nullptr;
    }

    struct RequirementData {
        int levels[2]{-1, -1};
        bool unmet[2]{};
        std::string skill, tag;
        bool full{};
    };

    inline const FUSIONHUD_RequirementSink* RequirementSink(const FUSIONHUD_InspectSubject* subject)
    {
        if (!subject || !FUSIONHUD_HAS(FUSIONHUD_InspectSubject, subject, requirementSink) ||
            subject->requirementTag != FUSIONHUD_REQUIREMENT_ROWS_V1 ||
            !subject->object || !subject->requirementSink || !subject->requirementSink->add) return nullptr;
        return subject->requirementSink;
    }

    inline bool PublishRequirements(const FUSIONHUD_RequirementSink& sink, const RequirementData& data,
        const std::string& title, const std::string& strength)
    {
        std::array<std::string, 2> numbers, names, icons;
        FUSIONHUD_RequirementCell cells[2]{};
        unsigned count = 0;
        for (unsigned i = 0; i < 2; ++i) {
            if (data.levels[i] < 0) continue;
            numbers[i] = std::to_string(data.levels[i]);
            names[i] = (i == 0 ? data.skill : strength) + " " + numbers[i];
            std::string_view tag = i == 0 ? std::string_view(data.tag) : "Unarmed";
            if (tag.starts_with('[') && tag.ends_with(']')) tag = tag.substr(1, tag.size() - 2);
            if (!data.full && !tag.empty()) icons[i] = std::string("fhl:").append(tag);
            cells[count++] = {sizeof(FUSIONHUD_RequirementCell), names[i].c_str(), numbers[i].c_str(),
                              icons[i].empty() ? nullptr : icons[i].c_str(), data.unmet[i],
                              data.full ? nullptr : RequirementGlyph(tag)};
        }
        return count && sink.add(sink.host, title.c_str(), cells, count == 2 ? &cells[1] : nullptr);
    }
}
