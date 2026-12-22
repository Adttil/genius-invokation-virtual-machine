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
            event.card, event.definition_id, table, context, context.position(), true, not event.effect_cancelled);
        return finish_card_effect<ActionSelection>(library, table, context, random);
    }

    template<std::size_t Index, class F>
    void visit_card_targets(const table& table, action_targets targets, const F& consider)
    {
        const auto visit = [&](action_target_id target)
        {
            targets[Index] = target;
            if(not consider(targets)) return;
            if constexpr(Index + 1 < std::tuple_size_v<action_targets>)
                visit_card_targets<Index + 1>(table, targets, consider);
        };
        for(auto player : table.players())
        {
            for(auto character : player.characters()) visit(character.id());
            for(auto support : player.supports()) visit(support.id());
            for(auto summon : player.summons()) visit(summon.id());
        }
    }

    inline std::optional<action_targets> resolve_card_targets(const definition_library& library,
        hand_card_view card, const std::optional<action_targets>& requested, random_fn& random)
    {
        const auto definition = library[card.definition_id()];
        if(not definition.can_handle<this_card_play, entity_category::hand_card>()) return {};
        const auto& table = card.table();
        std::optional<action_targets> chosen;
        std::size_t count = 0;
        const auto consider = [&](action_targets targets)
        {
            const auto result = definition.query(card_target_validation{ card, table, library, targets });
            if(result == target_validation::valid_complete || result == target_validation::valid_complete_or_continue)
            {
                // Reservoir sampling keeps only one complete target combination.
                if(requested)
                {
                    if(targets == *requested) chosen = targets;
                }
                else if(++count == 1 || (static_cast<std::uint64_t>(random()) * count >> 32) == 0)
                    chosen = targets;
            }
            return result == target_validation::valid_incomplete || result == target_validation::valid_complete_or_continue;
        };
        if(not consider({})) return chosen;
        if(requested)
        {
            action_targets prefix{};
            for(std::size_t i = 0; i != requested->size(); ++i)
            {
                const auto target = (*requested)[i];
                if(not target) break;
#ifndef NDEBUG
                debug_validate_entity(table, target, "play_card", "targets", true);
#endif
                if(not target.visit([&](auto id)
                {
                    if constexpr(std::same_as<decltype(id), std::nullptr_t>) return false;
                    else return bool(table[id]);
                })) return {};
                prefix[i] = target;
                if(not consider(prefix)) break;
            }
            return chosen;
        }

        visit_card_targets<0>(table, {}, consider);
        return chosen;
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
        const auto targets = resolve_card_targets(library, card, input.targets, random);
        if(not targets) return context.advance(skip);
        table[input.card].erase();
        prepare_broadcast(library, card_will_be_played{
            .card = input.card, .definition_id = card.definition_id(),
            .targets = *targets, .speed = card.state().cost.speed,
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
