#ifndef GIVM_DEFINITION_COMMANDS_SET_HEALTH_HPP
#define GIVM_DEFINITION_COMMANDS_SET_HEALTH_HPP

#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>

#include "../character_target.hpp"

namespace givm
{
    struct set_health_error
    {
        enum class reason
        {
            dynamic_input_in_root,
            invalid_target_player,
            invalid_target_selection,
            zero_value
        };

        reason cause;
        std::size_t value{};
    };

    inline std::string error_string(const set_health_error& error)
    {
        using reason = set_health_error::reason;
        switch(error.cause)
        {
        case reason::dynamic_input_in_root:
            return "set_health: cannot consume dynamic input in a root program";
        case reason::invalid_target_player:
            return "set_health: target.player must be self or opponent; got " + std::to_string(error.value);
        case reason::invalid_target_selection:
            return "set_health: target.selection must be character; got " + std::to_string(error.value);
        case reason::zero_value:
            return "set_health: value must be positive";
        }
        return {};
    }

    struct set_health_input
    {
        character_id target;
        std::uint32_t value;
    };

    struct set_health
    {
        using error_type = set_health_error;
        using input_type = set_health_input;

        relative_character_target target{ {}, std::numeric_limits<std::int32_t>::max() };
        std::uint32_t value{};
    };
}

#endif
