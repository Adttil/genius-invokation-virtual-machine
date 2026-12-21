#ifndef GIVM_DEFINITION_COMMANDS_USE_SKILL_HPP
#define GIVM_DEFINITION_COMMANDS_USE_SKILL_HPP

#include <cstddef>
#include <cstdint>
#include <string>

#include "../../table.hpp"
#include "../../enums/relative_player.hpp"
#include "../events.hpp"

namespace givm
{
    struct use_skill_error
    {
        enum class reason
        {
            dynamic_input_in_root,
            invalid_player,
            invalid_definition,
            conflicting_skill_selection
        };

        reason cause;
        std::uint64_t value{};
        std::size_t limit{};
    };

    inline std::string error_string(const use_skill_error& error)
    {
        using reason = use_skill_error::reason;
        switch(error.cause)
        {
        case reason::dynamic_input_in_root:
            return "use_skill: cannot consume dynamic input in a root program";
        case reason::invalid_player:
            return "use_skill: player must be self or opponent; got " + std::to_string(error.value);
        case reason::conflicting_skill_selection:
            return "use_skill: cannot specify both a skill definition and normal_attack";
        case reason::invalid_definition:
            return "use_skill: definition ID " + std::to_string(error.value) + " is outside skill_view definitions [0, " + std::to_string(error.limit) + ")";
        }
        return {};
    }

    struct use_skill_input
    {
        variant_entity_id<entity_category::skill, entity_category::player> source;
        optional_skill_definition_id definition{};
        action_targets targets{};
    };

    struct use_skill
    {
        using error_type = use_skill_error;

        using input_type = use_skill_input;

        relative_player player = relative_player::self;
        optional_skill_definition_id definition{};
        bool normal_attack = false;
    };
}

#endif
