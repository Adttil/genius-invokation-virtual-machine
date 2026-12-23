#ifndef GIVM_DEFINITION_COMMANDS_SELECT_HPP
#define GIVM_DEFINITION_COMMANDS_SELECT_HPP

#include <span>
#include <string>
#include <tuple>

#include "../events.hpp"
#include "../../utils/stack.hpp"

namespace givm
{
    struct select_error
    {
        enum class reason { dynamic_input_in_root };
        reason cause;
    };

    inline std::string error_string(const select_error&)
    {
        return "select: cannot consume dynamic input in a root program";
    }

    struct select_input
    {
        player_id player;
        effect_source_id source;
        std::span<const routine_call> options;
        action_targets targets{};
    };

    struct select
    {
        using error_type = select_error;
        using input_type = select_input;
    };
}

namespace givm::detail
{
    inline auto command_input_members(const select_input& input) noexcept
    {
        return std::tuple{ dynamic_array<routine_call>(input.options), input.player, input.source, input.targets };
    }
}

#endif
