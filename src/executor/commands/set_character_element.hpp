#ifndef GIVM_EXECUTOR_COMMANDS_SET_CHARACTER_ELEMENT_HPP
#define GIVM_EXECUTOR_COMMANDS_SET_CHARACTER_ELEMENT_HPP

#include <vector>

#include <givm/executor/compile_error.hpp>
#include <givm/executor/executor.hpp>
#include "../character_target.hpp"
#include "../program_writer.hpp"

namespace givm::detail
{
    template<bool Fixed>
    inline execution_state execute_set_character_element(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn&)
    {
        set_character_element_input input;
        if constexpr(Fixed)
        {
            const auto& command = context.instruction_data<1, set_character_element>(library);
            context.advance(instruction_extent<1, set_character_element>);
            const auto character = resolve_character_target<false>(table, command.character);
            if(not character) return continue_execution;
            input = { *character, command.value };
        }
        else
        {
            input = get<0>(context.stack().top<set_character_element_input>());
            context.stack().pop<set_character_element_input>();
            context.enter_next();
#ifndef NDEBUG
            debug_validate_entity(table, input.character, "set_character_element", "character");
            if(input.value > element::none)
                throw command_input_error{ "set_character_element", invalid_enum_argument{
                    "value", static_cast<std::size_t>(input.value) } };
#endif
        }
        table[input.character].state().element = input.value;
        return continue_execution;
    }

    inline void compile(program_writer& writer, const set_character_element& command, compile_mode)
    {
        if(command.character.offset == std::numeric_limits<std::int32_t>::max())
            writer.write(execute_fn{ execute_set_character_element<false> });
        else
        {
            writer.write(execute_fn{ execute_set_character_element<true> });
            writer.write(command);
        }
    }

    inline std::vector<set_character_element_error> check(
        const set_character_element& command, const definition_compile_context&, program_kind kind)
    {
        using reason = set_character_element_error::reason;
        std::vector<set_character_element_error> errors;
        if(command.character.offset == std::numeric_limits<std::int32_t>::max())
        {
            if(kind != program_kind::response) errors.push_back({ reason::dynamic_input_in_root });
            return errors;
        }
        if(command.character.player != relative_player::self && command.character.player != relative_player::opponent)
            errors.push_back({ reason::invalid_character_player, static_cast<std::size_t>(command.character.player) });
        if(command.character.selection != character_selection::character)
            errors.push_back({ reason::invalid_character_selection, static_cast<std::size_t>(command.character.selection) });
        if(command.value > element::none)
            errors.push_back({ reason::invalid_element, static_cast<std::size_t>(command.value) });
        return errors;
    }

    template<class TInputTypes>
    constexpr std::size_t input_marker(const set_character_element& command) noexcept
    {
        return command.character.offset == std::numeric_limits<std::int32_t>::max()
            ? TInputTypes::template index_of<set_character_element_input>() : std::size_t(-1);
    }
}

#endif
