#ifndef GIVM_EXECUTOR_COMMANDS_TRANSFER_HAND_CARD_HPP
#define GIVM_EXECUTOR_COMMANDS_TRANSFER_HAND_CARD_HPP

#include "remove_hand_card.hpp"
#include "draw_cards.hpp"

namespace givm::detail
{
    template<bool Fixed>
    inline execution_state execute_transfer_hand_card(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn&)
    {
        const auto apply = [&](hand_card_id card)
        {
            const auto target = table[other_player(card.player_id())];
            add_hand_entry<hand_entry_kind::added>(context, target, table[card.player_id()].take_hand_card(card));
        };
        if constexpr(Fixed)
        {
            const auto& command = context.instruction_data<1, transfer_hand_card>(library);
            if(const auto card = find_hand_card(table, command.player, *command.definition))
                apply(*card);
            return context.advance(instruction_extent<1, transfer_hand_card>);
        }
        else
        {
            const auto frame = context.stack().top<hand_card_id[]>();
            const std::span<const hand_card_id> cards = get<0>(frame);
#ifndef NDEBUG
            debug_validate_unique(cards, "transfer_hand_card", "cards");
            for(auto card : cards) debug_validate_entity(table, card, "transfer_hand_card", "cards");
#endif
            for(auto card : cards) apply(card);
            context.stack().pop<hand_card_id[]>();
            return context.enter_next();
        }
    }

    inline void compile(program_writer& writer, const transfer_hand_card& command, compile_mode)
    {
        if(command.definition)
        {
            writer.write(execute_fn{ execute_transfer_hand_card<true> });
            writer.write(command);
        }
        else writer.write(execute_fn{ execute_transfer_hand_card<false> });
    }

    inline std::vector<transfer_hand_card_error> check(
        const transfer_hand_card& command, const definition_compile_context& context, program_kind kind)
    {
        return check_hand_card_target(command, context, kind);
    }

    template<class TInputTypes>
    constexpr std::size_t input_marker(const transfer_hand_card& command) noexcept
    {
        return command.definition ? std::size_t(-1) : TInputTypes::template index_of<transfer_hand_card_input>();
    }
}

#endif
