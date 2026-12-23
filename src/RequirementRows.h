#pragma once
#include <fusionhud/Abi.h>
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
            subject->requirementTag != FUSIONHUD_REQUIREMENT_ROWS_V1 || subject->workbench ||
            !subject->object || !subject->requirementSink || !subject->requirementSink->add) return nullptr;
        return subject->requirementSink;
    }

    inline bool PublishRequirements(const FUSIONHUD_RequirementSink& sink, const RequirementData& data,
        const std::string& title, const std::string& strength)
    {
        std::array<std::string, 2> numbers, names;
        FUSIONHUD_RequirementCell cells[2]{};
        unsigned count = 0;
        for (unsigned i = 0; i < 2; ++i) {
            if (data.levels[i] < 0) continue;
            numbers[i] = std::to_string(data.levels[i]);
            names[i] = (i == 0 ? data.skill : strength) + " " + numbers[i];
            const char* icon = data.full ? nullptr : (i == 0 ? RequirementGlyph(data.tag) : "fhg:fist");
            cells[count++] = {sizeof(FUSIONHUD_RequirementCell), names[i].c_str(), numbers[i].c_str(), icon, data.unmet[i]};
        }
        return count && sink.add(sink.host, title.c_str(), cells, count == 2 ? &cells[1] : nullptr);
    }
}
