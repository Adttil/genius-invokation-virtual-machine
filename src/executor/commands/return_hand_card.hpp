#ifndef GIVM_EXECUTOR_COMMANDS_RETURN_HAND_CARD_HPP
#define GIVM_EXECUTOR_COMMANDS_RETURN_HAND_CARD_HPP

#include "insert_deck_card.hpp"
#include "remove_hand_card.hpp"

namespace givm::detail
{
    template<bool Fixed>
    inline execution_state execute_return_hand_card(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn& random)
    {
        const auto apply = [&](hand_card_id card, std::int32_t position)
        {
            const auto player = table[card.player_id()];
            const auto index = resolve_deck_position(position, player.deck_card_count(), random, "return_hand_card");
            player.insert_deck_card(index, player.take_hand_card(card));
        };
        if constexpr(Fixed)
        {
            const auto& command = context.instruction_data<1, return_hand_card>(library);
            if(const auto card = find_hand_card(table, command.player, *command.definition))
                apply(*card, command.position);
            return context.advance(instruction_extent<1, return_hand_card>);
        }
        else
        {
            const auto frame = context.stack().top<hand_card_id[], std::int32_t>();
            const std::span<const hand_card_id> cards = get<0>(frame);
#ifndef NDEBUG
            debug_validate_unique(cards, "return_hand_card", "cards");
            for(auto card : cards) debug_validate_entity(table, card, "return_hand_card", "cards");
#endif
            for(auto card : cards) apply(card, get<1>(frame));
            context.stack().pop<hand_card_id[], std::int32_t>();
            return context.enter_next();
        }
    }

    inline void compile(program_writer& writer, const return_hand_card& command, compile_mode)
    {
        if(command.definition)
        {
            writer.write(execute_fn{ execute_return_hand_card<true> });
            writer.write(command);
        }
        else writer.write(execute_fn{ execute_return_hand_card<false> });
    }

    inline std::vector<return_hand_card_error> check(
        const return_hand_card& command, const definition_compile_context& context, program_kind kind)
    {
        return check_hand_card_target(command, context, kind);
    }

    template<class TInputTypes>
    constexpr std::size_t input_marker(const return_hand_card& command) noexcept
    {
        return command.definition ? std::size_t(-1) : TInputTypes::template index_of<return_hand_card_input>();
    }
}

#endif
