#ifndef GIVM_EXECUTOR_COMMANDS_REMOVE_HAND_CARD_HPP
#define GIVM_EXECUTOR_COMMANDS_REMOVE_HAND_CARD_HPP

#include "../broadcast.hpp"
#ifndef NDEBUG
#include "../debug_validation.hpp"
#endif

namespace givm::detail
{
    inline optional_hand_card_id find_hand_card(const unrestricted_table& table,
        relative_player player, card_definition_id definition)
    {
        const auto self = table.state().self_player.get();
        for(auto card : table[player == relative_player::self ? self : other_player(self)].hand_cards())
            if(card.definition_id() == definition) return card.id();
        return {};
    }

    template<class T>
    std::vector<typename T::error_type> check_hand_card_target(
        const T& command, const definition_compile_context& context, program_kind kind)
    {
        using reason = typename T::error_type::reason;
        std::vector<typename T::error_type> errors;
        if(not command.definition)
        {
            if(kind != program_kind::response)
                errors.push_back({ .cause = reason::dynamic_input_in_root });
            return errors;
        }
        if(command.player != relative_player::self && command.player != relative_player::opponent)
            errors.push_back({ .cause = reason::invalid_player, .value = static_cast<std::size_t>(command.player) });
        const auto limit = context.definition_count<definition_category::card>();
        if((*command.definition).value() >= limit)
            errors.push_back({ .cause = reason::invalid_definition, .value = (*command.definition).value(), .limit = limit });
        return errors;
    }

    template<bool Fixed>
    inline execution_state execute_remove_hand_card(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn&)
    {
        const auto apply = [&](hand_card_id card) { table[card].erase(); };
        if constexpr(Fixed)
        {
            const auto& command = context.instruction_data<1, remove_hand_card>(library);
            if(const auto card = find_hand_card(table, command.player, *command.definition))
                apply(*card);
            return context.advance(instruction_extent<1, remove_hand_card>);
        }
        else
        {
            const auto frame = context.stack().top<hand_card_id[]>();
            const std::span<const hand_card_id> cards = get<0>(frame);
#ifndef NDEBUG
            debug_validate_unique(cards, "remove_hand_card", "cards");
            for(auto card : cards) debug_validate_entity(table, card, "remove_hand_card", "cards");
#endif
            for(auto card : cards) apply(card);
            context.stack().pop<hand_card_id[]>();
            return context.enter_next();
        }
    }

    inline void compile(program_writer& writer, const remove_hand_card& command, compile_mode)
    {
        if(command.definition)
        {
            writer.write(execute_fn{ execute_remove_hand_card<true> });
            writer.write(command);
        }
        else writer.write(execute_fn{ execute_remove_hand_card<false> });
    }

    inline std::vector<remove_hand_card_error> check(
        const remove_hand_card& command, const definition_compile_context& context, program_kind kind)
    {
        return check_hand_card_target(command, context, kind);
    }

    template<class TInputTypes>
    constexpr std::size_t input_marker(const remove_hand_card& command) noexcept
    {
        return command.definition ? std::size_t(-1) : TInputTypes::template index_of<remove_hand_card_input>();
    }
}

#endif
