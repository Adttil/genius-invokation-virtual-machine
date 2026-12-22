#ifndef GIVM_EXECUTOR_COMMANDS_SWAP_HAND_CARDS_HPP
#define GIVM_EXECUTOR_COMMANDS_SWAP_HAND_CARDS_HPP

#include "../broadcast.hpp"

namespace givm::detail
{
    inline execution_state execute_swap_hand_cards(
        const definition_library&, unrestricted_table& table,
        execution_context& context, random_fn&)
    {
        const auto first = table[table.state().active_player];
        const auto second = table[other_player(first.id())];
        // Only visit the original slots. Each incoming card occupies a new slot.
        const auto first_size = first.hand_cards<false>().size();
        const auto move = [&](auto from, auto to, std::size_t size)
        {
            const auto cards = from.template hand_cards<false>();
            for(std::size_t i = 0; i != size; ++i)
            {
                if(not cards[i]) continue;
                const auto added = to.add_hand_card(from.take_hand_card(cards[i].id()));
                record_hand_entry(context, added.id(), hand_entry_kind::added, false);
            }
        };
        move(second, first, second.hand_cards<false>().size());
        move(first, second, first_size);
        return context.enter_next();
    }

    inline void compile(program_writer& writer, const swap_hand_cards&, compile_mode)
    {
        writer.write(execute_fn{ execute_swap_hand_cards });
    }
}

#endif
