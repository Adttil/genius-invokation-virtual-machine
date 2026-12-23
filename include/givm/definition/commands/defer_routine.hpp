#ifndef GIVM_DEFINITION_COMMANDS_DEFER_ROUTINE_HPP
#define GIVM_DEFINITION_COMMANDS_DEFER_ROUTINE_HPP

#include <string>

#include "../events.hpp"

namespace givm
{
    struct defer_routine_error
    {
        enum class reason { dynamic_input_in_root };
        reason cause;
    };

    inline std::string error_string(const defer_routine_error&)
    {
        return "defer_routine: cannot consume dynamic input in a root program";
    }

    struct defer_routine_input
    {
        player_id player;
        effect_source_id source;
        routine_call call;
        action_targets targets{};
    };

    struct defer_routine
    {
        using error_type = defer_routine_error;
        using input_type = defer_routine_input;
    };
}

#endif
