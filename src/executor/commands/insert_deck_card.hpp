#ifndef GIVM_EXECUTOR_COMMANDS_INSERT_DECK_CARD_HPP
#define GIVM_EXECUTOR_COMMANDS_INSERT_DECK_CARD_HPP

#include "../program_writer.hpp"

#include <cstddef>
#include <vector>

#include <givm/executor/executor.hpp>
#include <givm/definition.hpp>

#ifndef NDEBUG
#include "../debug_validation.hpp"
#endif

namespace givm::detail
{
    template<bool Fixed>
    inline execution_state insert_deck_card_execute(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn&)
    {
        const auto insert = [&](player_handle<unrestricted_table> player, deck_card_insertion card)
        {
            const auto size = player.deck_card_count();
            const auto offset = static_cast<std::size_t>(card.position >= 0 ? card.position : -(card.position + 1));
#ifndef NDEBUG
            if constexpr(not Fixed)
                debug_validate_definition(library, card.definition, "insert_deck_card", "definition");
            if(offset > size)
                throw command_input_error{ "insert_deck_card", invalid_numeric_argument{ "position", offset, size } };
#endif
            const auto index = card.position >= 0 ? offset : size - offset;
            player.insert_deck_card(index, card.definition, library[card.definition].query(card_initial_state{}));
        };
        if constexpr(Fixed)
        {
            const auto& command = context.instruction_data<1, insert_deck_card>(library);
            insert(table[command.player], { *command.definition, command.position });
            return context.advance(instruction_extent<1, insert_deck_card>);
        }
        else
        {
            const auto frame = context.stack().top<deck_card_insertion[], player_id>();
#ifndef NDEBUG
            debug_validate_entity(table, get<1>(frame), "insert_deck_card", "player");
#endif
            const auto player = table[get<1>(frame)];
            for(const auto& card : get<0>(frame)) insert(player, card);
            context.stack().pop<deck_card_insertion[], player_id>();
            return context.enter_next();
        }
    }

    inline void compile(program_writer& writer, const insert_deck_card& command, compile_mode)
    {
        if(command.definition)
        {
            writer.write(execute_fn{ insert_deck_card_execute<true> });
            writer.write(command);
        }
        else writer.write(execute_fn{ insert_deck_card_execute<false> });
    }

    inline std::vector<insert_deck_card_error> check(const insert_deck_card& command,
        const definition_compile_context& context, program_kind kind)
    {
        using reason = insert_deck_card_error::reason;
        std::vector<insert_deck_card_error> errors;
        if(not command.definition)
        {
            if(kind != program_kind::response)
                errors.push_back({ .cause = reason::dynamic_input_in_root });
            return errors;
        }
        if(command.player.index() >= 2)
            errors.push_back({ .cause = reason::invalid_player, .value = command.player.index() });
        const auto limit = context.definition_count<definition_category::card>();
        const auto id = command.definition.get().value();
        if(id >= limit)
            errors.push_back({ .cause = reason::invalid_definition, .value = id, .limit = limit });
        return errors;
    }

    template<class TInputTypes>
    constexpr std::size_t input_marker(const insert_deck_card& command) noexcept
    {
        return command.definition ? std::size_t(-1) : TInputTypes::template index_of<insert_deck_card_input>();
    }
}

#endif
