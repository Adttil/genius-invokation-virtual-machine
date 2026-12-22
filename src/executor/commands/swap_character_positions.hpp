#ifndef GIVM_EXECUTOR_COMMANDS_SWAP_CHARACTER_POSITIONS_HPP
#define GIVM_EXECUTOR_COMMANDS_SWAP_CHARACTER_POSITIONS_HPP

#include <vector>

#include <givm/executor/compile_error.hpp>
#include <givm/executor/executor.hpp>
#include "../character_target.hpp"
#include "../program_writer.hpp"

namespace givm::detail
{
    template<bool Fixed>
    inline execution_state execute_swap_character_positions(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn&)
    {
        swap_character_positions_input input;
        if constexpr(Fixed)
        {
            const auto& command = context.instruction_data<1, swap_character_positions>(library);
            context.advance(instruction_extent<1, swap_character_positions>);
            const auto first = resolve_character_target<false>(table, command.first);
            const auto second = resolve_character_target<false>(table, command.second);
            if(not first || not second) return continue_execution;
            input = { *first, *second };
        }
        else
        {
            input = get<0>(context.stack().top<swap_character_positions_input>());
            context.stack().pop<swap_character_positions_input>();
            context.enter_next();
#ifndef NDEBUG
            debug_validate_entity(table, input.first, "swap_character_positions", "first");
            debug_validate_entity(table, input.second, "swap_character_positions", "second");
            if(input.first.player_id() != input.second.player_id())
                throw command_input_error{ "swap_character_positions", invalid_entity_relation{
                    "second", invalid_entity_relation::reason::different_players } };
#endif
        }
        table[input.first.player_id()].swap_character_positions(input.first, input.second);
        return continue_execution;
    }

    inline void compile(program_writer& writer, const swap_character_positions& command, compile_mode)
    {
        if(command.second.offset == std::numeric_limits<std::int32_t>::max())
            writer.write(execute_fn{ execute_swap_character_positions<false> });
        else
        {
            writer.write(execute_fn{ execute_swap_character_positions<true> });
            writer.write(command);
        }
    }

    inline std::vector<swap_character_positions_error> check(
        const swap_character_positions& command, const definition_compile_context&, program_kind kind)
    {
        using reason = swap_character_positions_error::reason;
        std::vector<swap_character_positions_error> errors;
        if(command.second.offset == std::numeric_limits<std::int32_t>::max())
        {
            if(kind != program_kind::response) errors.push_back({ reason::dynamic_input_in_root });
            return errors;
        }
        const auto first = command.first.player;
        const auto second = command.second.player;
        const bool valid_first = first == relative_player::self || first == relative_player::opponent;
        const bool valid_second = second == relative_player::self || second == relative_player::opponent;
        if(not valid_first)
            errors.push_back({ reason::invalid_first_player, static_cast<std::size_t>(first) });
        if(command.first.selection != character_selection::character)
            errors.push_back({ reason::invalid_first_selection, static_cast<std::size_t>(command.first.selection) });
        if(not valid_second)
            errors.push_back({ reason::invalid_second_player, static_cast<std::size_t>(second) });
        if(command.second.selection != character_selection::character)
            errors.push_back({ reason::invalid_second_selection, static_cast<std::size_t>(command.second.selection) });
        if(valid_first && valid_second && first != second)
            errors.push_back({ reason::different_players });
        return errors;
    }

    template<class TInputTypes>
    constexpr std::size_t input_marker(const swap_character_positions& command) noexcept
    {
        return command.second.offset == std::numeric_limits<std::int32_t>::max()
            ? TInputTypes::template index_of<swap_character_positions_input>() : std::size_t(-1);
    }
}

#endif
