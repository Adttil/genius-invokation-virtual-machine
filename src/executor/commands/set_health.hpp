#ifndef GIVM_EXECUTOR_COMMANDS_SET_HEALTH_HPP
#define GIVM_EXECUTOR_COMMANDS_SET_HEALTH_HPP

#include <algorithm>
#include <vector>

#include <givm/executor/compile_error.hpp>
#include <givm/executor/executor.hpp>
#include "../character_target.hpp"
#include "../program_writer.hpp"

namespace givm::detail
{
    template<bool Fixed>
    inline execution_state execute_set_health(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn&)
    {
        set_health_input input;
        if constexpr(Fixed)
        {
            const auto& command = context.instruction_data<1, set_health>(library);
            context.advance(instruction_extent<1, set_health>);
            const auto target = resolve_character_target<false>(table, command.target);
            if(not target) return continue_execution;
            input = { *target, command.value };
        }
        else
        {
            input = get<0>(context.stack().top<set_health_input>());
            context.stack().pop<set_health_input>();
            context.enter_next();
#ifndef NDEBUG
            debug_validate_entity(table, input.target, "set_health", "target");
            if(input.value == 0)
                throw command_input_error{ "set_health", invalid_numeric_argument{ "value", 0, 0,
                    invalid_numeric_argument::constraint_kind::nonzero } };
#endif
        }
        auto& state = table[input.target].state();
        if(state.alive && state.health != 0)
            state.health = std::min(input.value, state.max_health);
        return continue_execution;
    }

    inline void compile(program_writer& writer, const set_health& command, compile_mode)
    {
        if(command.target.offset == std::numeric_limits<std::int32_t>::max())
            writer.write(execute_fn{ execute_set_health<false> });
        else
        {
            writer.write(execute_fn{ execute_set_health<true> });
            writer.write(command);
        }
    }

    inline std::vector<set_health_error> check(
        const set_health& command, const definition_compile_context&, program_kind kind)
    {
        using reason = set_health_error::reason;
        std::vector<set_health_error> errors;
        if(command.target.offset == std::numeric_limits<std::int32_t>::max())
        {
            if(kind != program_kind::response) errors.push_back({ reason::dynamic_input_in_root });
            return errors;
        }
        if(command.target.player != relative_player::self && command.target.player != relative_player::opponent)
            errors.push_back({ reason::invalid_target_player, static_cast<std::size_t>(command.target.player) });
        if(command.target.selection != character_selection::character)
            errors.push_back({ reason::invalid_target_selection, static_cast<std::size_t>(command.target.selection) });
        if(command.value == 0) errors.push_back({ reason::zero_value });
        return errors;
    }

    template<class TInputTypes>
    constexpr std::size_t input_marker(const set_health& command) noexcept
    {
        return command.target.offset == std::numeric_limits<std::int32_t>::max()
            ? TInputTypes::template index_of<set_health_input>() : std::size_t(-1);
    }
}

#endif
