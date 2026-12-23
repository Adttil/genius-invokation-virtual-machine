#ifndef GIVM_EXECUTOR_COMMANDS_ADD_SUMMON_HPP
#define GIVM_EXECUTOR_COMMANDS_ADD_SUMMON_HPP

#include "../program_writer.hpp"

#include <vector>

#ifndef NDEBUG
#include "../debug_validation.hpp"
#endif

#include <algorithm>

#include "../settlement.hpp"
#include <givm/definition.hpp>
#include <givm/macro_define.hpp>

namespace givm::detail
{
    struct summon_state_change_data
    {
        relative_player player;
        definition_id<definition_category::summon> definition;
        summon_state state;
    };

    constexpr summon_state clamp_summon_state(summon_state state, summon_state limit) noexcept
    {
        return { std::min(state.value, limit.value), std::min(state.usages, limit.usages) };
    }

    inline void add_new_summon(unrestricted_table& table, execution_context& context,
        player_id player, summon_definition_id definition, summon_state state)
    {
        const auto id = table[player].add(definition, state).id();
        append_single_event_record(context, id, this_summon_enter{});
        append_event_record(context, summoned{ id });
    }

    template<bool Fixed, bool IgnoreLimit>
    execution_state apply_summon_addition(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn&)
    {
        add_summon_input input;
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
            input = get<0>(context.stack().top<add_summon_input>());
            context.stack().pop<add_summon_input>();
            context.enter_next();
        }
#ifndef NDEBUG
        debug_validate_entity(table, input.player, "add_summon", "player");
        debug_validate_definition(library, input.definition, "add_summon", "definition");
#endif
        const auto player = std::as_const(table)[input.player];
        auto remaining_capacity = player.state().summon_limit;
        if(remaining_capacity == 0)
            return continue_execution;
        for([[maybe_unused]] const auto existing : player.summons())
        {
            if(--remaining_capacity == 0)
                return continue_execution;
        }
        if constexpr(not IgnoreLimit)
            input.state = clamp_summon_state(input.state, library[input.definition].query(summon_state_limit{}));
        add_new_summon(table, context, input.player, input.definition, input.state);
        return continue_execution;
    }

    inline void compile(program_writer& writer, const givm::add_summon& command, compile_mode)
    {
        if(command.definition)
        {
            writer.write(command.ignore_limit
                ? execute_fn{ apply_summon_addition<true, true> }
                : execute_fn{ apply_summon_addition<true, false> });
            writer.write(summon_state_change_data{
                command.player, command.definition.get<definition_category::summon>(), command.state });
        }
        else
            writer.write(command.ignore_limit
                ? execute_fn{ apply_summon_addition<false, true> }
                : execute_fn{ apply_summon_addition<false, false> });
    }
}

namespace givm::detail
{
    inline std::vector<add_summon::error_type> check(const add_summon& command,
        const definition_compile_context& context, program_kind kind)
    {
        using reason = add_summon::error_type::reason;
        std::vector<add_summon::error_type> errors;
        if(not command.definition)
        {
            if(kind != program_kind::effect)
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
    constexpr std::size_t input_marker(const add_summon& command) noexcept
    {
        return not command.definition ? TInputTypes::template index_of<add_summon::input_type>() : std::size_t(-1);
    }
}

#endif
