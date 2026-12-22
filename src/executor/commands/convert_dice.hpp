#ifndef GIVM_EXECUTOR_COMMANDS_CONVERT_DICE_HPP
#define GIVM_EXECUTOR_COMMANDS_CONVERT_DICE_HPP

#include <cstdint>
#include <limits>
#include <vector>

#include <givm/executor/compile_error.hpp>
#include <givm/executor/executor.hpp>
#include "../program_writer.hpp"
#ifndef NDEBUG
#include "../debug_validation.hpp"
#endif

namespace givm::detail
{
    template<bool Fixed>
    inline execution_state execute_convert_dice(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn&)
    {
        convert_dice_input input;
        if constexpr(Fixed)
        {
            const auto& command = context.instruction_data<1, convert_dice>(library);
            const auto self = table.state().self_player.get();
#ifndef NDEBUG
            debug_validate_entity(table, self, "convert_dice", "self_player");
#endif
            input = { command.player == relative_player::self ? self : other_player(self), command.dice, command.target };
            context.advance(instruction_extent<1, convert_dice>);
        }
        else
        {
            input = get<0>(context.stack().top<convert_dice_input>());
            context.stack().pop<convert_dice_input>();
            context.enter_next();
#ifndef NDEBUG
            debug_validate_entity(table, input.player, "convert_dice", "player");
            if(input.target > elemental_dice::omni)
                throw command_input_error{ "convert_dice", invalid_enum_argument{ "target", static_cast<std::size_t>(input.target) } };
#endif
        }
        auto& available = table[input.player].state().dice;
        const auto count = input.dice.total();
#ifndef NDEBUG
        if(not available.contains(input.dice))
            throw command_input_error{ "convert_dice", insufficient_dice_argument{ input.player, input.dice, available } };
        const auto result = available[input.target] - input.dice[input.target] + count;
        if(result > std::numeric_limits<std::uint8_t>::max())
            throw command_input_error{ "convert_dice", invalid_numeric_argument{ "dice", result, std::numeric_limits<std::uint8_t>::max() } };
#endif
        available -= input.dice;
        available[input.target] += static_cast<std::uint8_t>(count);
        return continue_execution;
    }

    inline void compile(program_writer& writer, const convert_dice& command, compile_mode)
    {
        if(command.player == static_cast<relative_player>(-1))
            writer.write(execute_fn{ execute_convert_dice<false> });
        else if(command.dice.total() != 0)
        {
            writer.write(execute_fn{ execute_convert_dice<true> });
            writer.write(command);
        }
    }

    inline std::vector<convert_dice_error> check(
        const convert_dice& command, const definition_compile_context&, program_kind kind)
    {
        using reason = convert_dice_error::reason;
        std::vector<convert_dice_error> errors;
        if(command.player == static_cast<relative_player>(-1))
        {
            if(kind != program_kind::response) errors.push_back({ reason::dynamic_input_in_root });
            return errors;
        }
        if(command.player != relative_player::self && command.player != relative_player::opponent)
            errors.push_back({ reason::invalid_player, static_cast<std::size_t>(command.player) });
        if(command.target > elemental_dice::omni)
            errors.push_back({ reason::invalid_target, static_cast<std::size_t>(command.target) });
        if(command.dice.total() > std::numeric_limits<std::uint8_t>::max())
            errors.push_back({ reason::too_many_dice, command.dice.total() });
        return errors;
    }

    template<class TInputTypes>
    constexpr std::size_t input_marker(const convert_dice& command) noexcept
    {
        return command.player == static_cast<relative_player>(-1)
            ? TInputTypes::template index_of<convert_dice_input>() : std::size_t(-1);
    }
}

#endif
