#ifndef GIVM_EXECUTOR_COMMANDS_ENTER_CHARACTER_HPP
#define GIVM_EXECUTOR_COMMANDS_ENTER_CHARACTER_HPP

#include "../program_writer.hpp"

#include <limits>
#include <vector>

#include <givm/executor/executor.hpp>
#include <givm/definition.hpp>

#ifndef NDEBUG
#include "../debug_validation.hpp"
#endif

namespace givm::detail
{
    inline execution_state enter_character_execute(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn&
    )
    {
        const auto& instruction = context.instruction_data<1, givm::enter_character>(library);
#ifndef NDEBUG
        debug_validate_entity(table, instruction.player, "enter_character", "player");
        debug_validate_definition(library, instruction.definition.get<definition_category::character>(), "enter_character", "definition");
#endif
        const auto player = table[instruction.player];
        const auto count = static_cast<std::uint32_t>(player.characters<false>().size());
        const auto position = instruction.position == std::numeric_limits<std::uint32_t>::max()
            ? count : instruction.position;
#ifndef NDEBUG
        if(position > count)
            throw command_input_error{ "enter_character", invalid_numeric_argument{ "position", position, count } };
#endif
        const auto definition = library[*instruction.definition];
        auto state = definition.query(character_initial_state{});
        state.position = position;
        const auto character = player.add(*instruction.definition, state);
        for(std::size_t skill_index = 0; ; ++skill_index)
        {
            const auto skill = definition.query(character_initial_skill{ skill_index });
            if(not skill)
                break;
#ifndef NDEBUG
            debug_validate_definition(library, skill.get<definition_category::skill>(), "enter_character", "initial_skill");
#endif
            character.add(skill.get<definition_category::skill>(), {});
        }

        return context.advance(instruction_extent<1, givm::enter_character>);
    }

    inline void compile(program_writer& writer, const givm::enter_character& command, compile_mode)
    {
        writer.write(execute_fn{ &enter_character_execute });
        writer.write(command);
    }
}

namespace givm::detail
{
    inline std::vector<enter_character::error_type> check(const enter_character& command,
        const definition_compile_context& context, program_kind)
    {
        using reason = enter_character::error_type::reason;
        std::vector<enter_character::error_type> errors;
        if(command.player.index() >= 2)
            errors.push_back({ .cause = reason::invalid_player, .value = command.player.index() });
        if(not command.definition || command.definition.get<definition_category::character>().value() >= context.definition_count<definition_category::character>())
            errors.push_back({ .cause = reason::invalid_definition, .value = command.definition ? command.definition.get<definition_category::character>().value() : command.definition.value(), .limit = context.definition_count<definition_category::character>() });
        return errors;
    }
}

#endif
