#ifndef GIVM_DEFINITION_COMMANDS_TRIGGER_END_PHASE_HPP
#define GIVM_DEFINITION_COMMANDS_TRIGGER_END_PHASE_HPP

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <tuple>

#include "../../table.hpp"
#include "../../enums/relative_player.hpp"
#include "../../utils/stack.hpp"

namespace givm
{
    struct trigger_end_phase_error
    {
        enum class reason
        {
            dynamic_input_in_root,
            invalid_player,
            invalid_definition
        };

        reason cause;
        std::uint64_t value{};
        std::size_t limit{};
    };

    inline std::string error_string(const trigger_end_phase_error& error)
    {
        using reason = trigger_end_phase_error::reason;
        switch(error.cause)
        {
        case reason::dynamic_input_in_root:
            return "trigger_end_phase: cannot consume dynamic input in a root program";
        case reason::invalid_player:
            return "trigger_end_phase: player must be self or opponent; got " + std::to_string(error.value);
        case reason::invalid_definition:
            return "trigger_end_phase: definition ID " + std::to_string(error.value) + " is outside summon_view definitions [0, " + std::to_string(error.limit) + ")";
        }
        return {};
    }

    struct trigger_end_phase_input
    {
        std::span<const summon_id> summons;
    };

    struct trigger_end_phase
    {
        using error_type = trigger_end_phase_error;

        using input_type = trigger_end_phase_input;

        relative_player player = relative_player::self;
        optional_summon_definition_id definition{};
    };
}

namespace givm::detail
{
    inline auto command_input_members(const trigger_end_phase_input& input) noexcept
    {
        return std::tuple{ dynamic_array<summon_id>(input.summons) };
    }
}

#endif
