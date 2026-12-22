#ifndef GIVM_DEFINITION_COMMANDS_SKIP_ACTION_HPP
#define GIVM_DEFINITION_COMMANDS_SKIP_ACTION_HPP

#include <cstddef>
#include <string>

#include "../../enums/relative_player.hpp"

namespace givm
{
    struct skip_action_error
    {
        enum class reason { invalid_player };

        reason cause;
        std::size_t value{};
    };

    inline std::string error_string(const skip_action_error& error)
    {
        return "skip_action: player must be self or opponent; got " + std::to_string(error.value);
    }

    struct skip_action
    {
        using error_type = skip_action_error;

        relative_player player = relative_player::opponent;
    };
}

#endif
