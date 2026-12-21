#ifndef GIVM_EXECUTOR_COMMANDS_SUMMON_HPP
#define GIVM_EXECUTOR_COMMANDS_SUMMON_HPP

#include "../program_writer.hpp"

#include <vector>
#include <optional>

#ifndef NDEBUG
#include "../debug_validation.hpp"
#endif

#include "add_summon.hpp"
#include <givm/macro_define.hpp>

namespace givm::detail
{
    template<bool IgnoreLimit>
    inline std::optional<execution_state> prepare_summoning(
        const definition_library& library, unrestricted_table& table, execution_context& context,
        random_fn& random, summon_input input, execution_position resume)
    {
#ifndef NDEBUG
        debug_validate_entity(table, input.player, "summon", "player");
        debug_validate_definition(library, input.definition, "summon", "definition");
#endif
        const auto definition = library[input.definition];
        if constexpr(not IgnoreLimit)
            input.state = clamp_summon_state(input.state, definition.query(summon_state_limit{}));
        const auto player = std::as_const(table)[input.player];
        size_t summon_count = 0;
        for(const auto existing : player.summons())
        {
            ++summon_count;
            if(existing.definition_id() != input.definition)
                continue;
            if(not definition.can_handle<this_summon_resummon, entity_category::summon>())
                return {};
            this_summon_resummon event{ input.state };
            prepare_single_response(event, existing.id(), table, context, resume);
            if(not continue_single_response<this_summon_resummon, summon_id>(library, table, context, random)) return continue_execution;
            pop_single_response<this_summon_resummon, summon_id>(context);
            return std::nullopt;
        }

        if(summon_count >= player.state().summon_limit)
            return {};
        table[input.player].add(input.definition, input.state);
        return {};
    }

    inline execution_state finish_resummoning(
        const definition_library& library, unrestricted_table& table, execution_context& context, random_fn& random)
    {
        if(not continue_single_response<this_summon_resummon, summon_id>(library, table, context, random)) return continue_execution;
        pop_single_response<this_summon_resummon, summon_id>(context);
        return context.advance(response_extent<this_summon_resummon>);
    }

    template<bool Fixed, bool IgnoreLimit>
    execution_state execute_summon(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn& random)
    {
        summon_input input;
        if constexpr(Fixed)
        {
            const auto& command = context.instruction_data<1, summon_state_change_data>(library);
            input = {
                .player = command.player == relative_player::self
                    ? table.state().self_player.get() : other_player(table.state().self_player.get()),
                .definition = command.definition, .state = command.state
            };
            context.advance(instruction_extent<1, summon_state_change_data>);
        }
        else
        {
            input = get<0>(context.stack().top<summon_input>());
            context.stack().pop<summon_input>();
            context.enter_next();
        }

        if(const auto state = prepare_summoning<IgnoreLimit>(library, table, context, random, input, context.position()))
            return *state;
        return context.advance(response_extent<this_summon_resummon>);
    }

    inline void compile(program_writer& writer, const givm::summon& command, compile_mode)
    {
        if(command.definition)
        {
            writer.write(command.ignore_limit
                ? execute_fn{ execute_summon<true, true> }
                : execute_fn{ execute_summon<true, false> });
            writer.write(summon_state_change_data{
                command.player, command.definition.get<definition_category::summon>(), command.state });
        }
        else
            writer.write(command.ignore_limit
                ? execute_fn{ execute_summon<false, true> }
                : execute_fn{ execute_summon<false, false> });
        compile_single_response<this_summon_resummon, summon_id>(writer, finish_resummoning);
    }
}

namespace givm::detail
{
    inline std::vector<summon::error_type> check(const summon& command, const definition_compile_context& context, program_kind kind)
    {
        using reason = summon::error_type::reason;
        std::vector<summon::error_type> errors;
        if(not command.definition)
        {
            if(kind != program_kind::response)
                errors.push_back({ .cause = reason::dynamic_input_in_root });
            return errors;
        }
        if(command.player != relative_player::self && command.player != relative_player::opponent)
            errors.push_back({ .cause = reason::invalid_player, .value = static_cast<std::size_t>(command.player) });
        if(command.definition.get<definition_category::summon>().value() >= context.definition_count<definition_category::summon>())
            errors.push_back({ .cause = reason::invalid_definition, .value = command.definition.get<definition_category::summon>().value(), .limit = context.definition_count<definition_category::summon>() });
        return errors;
    }
}

#include <givm/macro_undef.hpp>

namespace givm::detail
{
    template<class TInputTypes>
    constexpr std::size_t input_marker(const summon& command) noexcept
    {
        return not command.definition ? TInputTypes::template index_of<summon::input_type>() : std::size_t(-1);
    }
}

#endif
