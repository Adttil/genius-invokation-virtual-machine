#ifndef GIVM_EXECUTOR_COMMANDS_PLAY_CARD_HPP
#define GIVM_EXECUTOR_COMMANDS_PLAY_CARD_HPP

#include "remove_hand_card.hpp"

namespace givm::detail
{
    template<bool ActionSelection>
    inline execution_state finish_card_effect(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn& random
    )
    {
        if(not continue_single_response<this_card_play, hand_card_id>(library, table, context, random)) return continue_execution;
        const auto frame = context.stack().top<single_response_progress<hand_card_id>, this_card_play, response_return>();
        const auto definition = get<0>(frame).definition;
        const auto event = get<1>(frame);
        pop_single_response<this_card_play, hand_card_id>(context);
        const auto speed = get<0>(context.stack().top<action_speed>());
        append_event_record(context, card_played{ event.card, definition, event.targets, speed });
        if constexpr(not ActionSelection) context.stack().pop<action_speed>();
        return context.advance(response_extent<this_card_play>);
    }

    template<bool ActionSelection>
    inline execution_state broadcast_card_will_be_played(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn& random
    )
    {
        if(not continue_broadcast<card_will_be_played>(library, table, context, random))
        {
            return continue_execution;
        }
        const auto event = get<0>(context.stack().top<
            card_will_be_played, response_return>());
        pop_broadcast<card_will_be_played>(context);
        context.advance(response_extent<card_will_be_played>);
        context.stack().push(event.speed);
        // The played card is already out of hand, but retains its definition and state.
        prepare_single_response(this_card_play{ .card = event.card, .targets = event.targets },
            event.card, event.definition_id, table, context, context.position(), response_filter::unconditional, not event.effect_cancelled);
        return finish_card_effect<ActionSelection>(library, table, context, random);
    }

    template<bool Fixed>
    inline execution_state prepare_card_command(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn& random)
    {
        constexpr auto skip = response_extent<card_will_be_played> + response_extent<this_card_play>;
        play_card_input input;
        if constexpr(Fixed)
        {
            const auto& command = context.instruction_data<1, play_card>(library);
            const auto card = find_hand_card(table, command.player, *command.definition);
            context.advance(instruction_extent<1, play_card>);
            if(not card) return context.advance(skip);
            input.card = *card;
        }
        else
        {
            input = get<0>(context.stack().top<play_card_input>());
            context.stack().pop<play_card_input>();
            context.enter_next();
#ifndef NDEBUG
            debug_validate_entity(table, input.card, "play_card", "card", true);
#endif
            if(not table[input.card]) return context.advance(skip);
        }
        const auto card = std::as_const(table)[input.card];
        if(not library[card.definition_id()].can_handle<this_card_play, entity_category::hand_card>())
            return context.advance(skip);
#ifndef NDEBUG
        if constexpr(not Fixed)
            for(const auto target : input.targets)
                debug_validate_entity(table, target, "play_card", "targets", true);
#endif
        table[input.card].erase();
        prepare_broadcast(library, card_will_be_played{
            .card = input.card, .definition_id = card.definition_id(),
            .targets = input.targets, .speed = card.state().cost.speed,
            .effect_cancelled = card.state().effect_cancelled
        }, table, context.stack(), context.position());
        return broadcast_card_will_be_played<false>(library, table, context, random);
    }

    inline void compile(program_writer& writer, const play_card& command, compile_mode)
    {
        if(command.definition)
        {
            writer.write(execute_fn{ prepare_card_command<true> });
            writer.write(command);
        }
        else writer.write(execute_fn{ prepare_card_command<false> });
        compile_broadcast<card_will_be_played>(writer, broadcast_card_will_be_played<false>);
        compile_single_response<this_card_play, hand_card_id>(writer, finish_card_effect<false>);
    }

    inline std::vector<play_card_error> check(
        const play_card& command, const definition_compile_context& context, program_kind kind)
    {
        return check_hand_card_target(command, context, kind);
    }

    template<class TInputTypes>
    constexpr std::size_t input_marker(const play_card& command) noexcept
    {
        return command.definition ? std::size_t(-1) : TInputTypes::template index_of<play_card_input>();
    }
}

#endif
