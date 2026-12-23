#ifndef GIVM_EXECUTOR_COMMANDS_ADD_SUPPORT_HPP
#define GIVM_EXECUTOR_COMMANDS_ADD_SUPPORT_HPP

#include "../program_writer.hpp"

#include <vector>

#ifndef NDEBUG
#include "../debug_validation.hpp"
#endif

#include <algorithm>
#include <utility>

#include "../broadcast.hpp"
#include <givm/definition.hpp>

namespace givm::detail
{
    struct support_state_change_data
    {
        relative_player player;
        definition_id<definition_category::support> definition;
        support_state state;
    };

    constexpr support_state clamp_support_state(support_state state, support_state limit) noexcept
    {
        return { std::min(state.count, limit.count), std::min(state.round_usages, limit.round_usages) };
    }

    inline bool has_support_space(player_view player)
    {
        auto remaining = player.state().support_limit;
        if(remaining == 0) return false;
        for([[maybe_unused]] const auto existing : player.supports())
            if(--remaining == 0) return false;
        return true;
    }

    inline execution_state finish_support_enter(const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn& random)
    {
        if(not continue_single_response<this_support_enter, support_id>(library, table, context, random))
            return continue_execution;
        const auto id = get<0>(context.stack().top<single_response_progress<support_id>,
            this_support_enter, response_return>()).handler;
        pop_single_response<this_support_enter, support_id>(context);
        append_event_record(context, support_added{ id });
        return context.advance(response_extent<this_support_enter>);
    }

    template<bool Fixed, bool IgnoreLimit, bool TriggerSelfEnter>
    inline execution_state apply_support_addition(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn& random)
    {
        add_support_input input;
        if constexpr(Fixed)
        {
            const auto& command = context.instruction_data<1, support_state_change_data>(library);
            input = {
                .player = command.player == relative_player::self
                    ? table.state().self_player.get() : other_player(table.state().self_player.get()),
                .definition = command.definition, .state = command.state
            };
            context.advance(instruction_extent<1, support_state_change_data>);
        }
        else
        {
            input = get<0>(context.stack().top<add_support_input>());
            context.stack().pop<add_support_input>();
            context.enter_next();
        }

#ifndef NDEBUG
        debug_validate_entity(table, input.player, "add_support", "player");
        debug_validate_definition(library, input.definition, "add_support", "definition");
#endif
        constexpr auto extent = TriggerSelfEnter ? response_extent<this_support_enter> : 0;
        if(not has_support_space(std::as_const(table)[input.player]))
            return context.advance(extent);
        if constexpr(not IgnoreLimit)
            input.state = clamp_support_state(input.state, library[input.definition].query(support_state_limit{}));
        const auto id = table[input.player].add(input.definition, input.state).id();
        if constexpr(TriggerSelfEnter)
        {
            if(library[input.definition].can_handle<this_support_enter, entity_category::support>())
            {
                prepare_single_response(this_support_enter{}, id, table, context, context.position());
                return finish_support_enter(library, table, context, random);
            }
        }
        append_event_record(context, support_added{ id });
        return context.advance(extent);
    }

    template<bool TriggerSelfEnter>
    void compile_support_addition(program_writer& writer, const givm::add_support& command)
    {
        if(command.definition)
        {
            writer.write(command.ignore_limit
                ? execute_fn{ apply_support_addition<true, true, TriggerSelfEnter> }
                : execute_fn{ apply_support_addition<true, false, TriggerSelfEnter> });
            writer.write(support_state_change_data{
                command.player, command.definition.get<definition_category::support>(), command.state });
        }
        else
            writer.write(command.ignore_limit
                ? execute_fn{ apply_support_addition<false, true, TriggerSelfEnter> }
                : execute_fn{ apply_support_addition<false, false, TriggerSelfEnter> });
        if constexpr(TriggerSelfEnter)
            compile_single_response<this_support_enter, support_id>(writer, finish_support_enter);
    }

    inline void compile(program_writer& writer, const givm::add_support& command, compile_mode)
    {
        if(command.trigger_self_enter) compile_support_addition<true>(writer, command);
        else compile_support_addition<false>(writer, command);
    }
}

namespace givm::detail
{
    inline std::vector<add_support::error_type> check(const add_support& command,
        const definition_compile_context& context, program_kind kind)
    {
        using reason = add_support::error_type::reason;
        std::vector<add_support::error_type> errors;
        if(not command.definition)
        {
            if(kind != program_kind::effect)
                errors.push_back({ .cause = reason::dynamic_input_in_root });
            return errors;
        }
        if(command.player != relative_player::self && command.player != relative_player::opponent)
            errors.push_back({ .cause = reason::invalid_player, .value = static_cast<std::size_t>(command.player) });
        if(command.definition.get<definition_category::support>().value() >= context.definition_count<definition_category::support>())
            errors.push_back({ .cause = reason::invalid_definition, .value = command.definition.get<definition_category::support>().value(), .limit = context.definition_count<definition_category::support>() });
        return errors;
    }
}


namespace givm::detail
{
    template<class TInputTypes>
    constexpr std::size_t input_marker(const add_support& command) noexcept
    {
        return not command.definition ? TInputTypes::template index_of<add_support::input_type>() : std::size_t(-1);
    }
}

#endif
