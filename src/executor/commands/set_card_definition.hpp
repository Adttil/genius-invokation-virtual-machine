#ifndef GIVM_EXECUTOR_COMMANDS_SET_CARD_DEFINITION_HPP
#define GIVM_EXECUTOR_COMMANDS_SET_CARD_DEFINITION_HPP

#include "add_card_status.hpp"

namespace givm::detail
{
    inline execution_state execute_set_card_definition(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn&)
    {
        const auto input = get<0>(context.stack().top<set_card_definition_input>());
        context.stack().pop<set_card_definition_input>();
#ifndef NDEBUG
        debug_validate_entity(table, input.card, "set_card_definition", "card");
        debug_validate_definition(library, input.definition, "set_card_definition", "definition");
#endif
        input.card.visit([&](auto id)
        {
            const auto card = table[id];
            card.set_definition(input.definition);
            rebuild_card_state(library, card);
        });
        return context.enter_next();
    }

    inline void compile(program_writer& writer, const set_card_definition&, compile_mode)
    {
        writer.write(execute_fn{ execute_set_card_definition });
    }

    inline std::vector<set_card_definition_error> check(
        const set_card_definition&, const definition_compile_context&, program_kind kind)
    {
        if(kind != program_kind::response)
            return { { set_card_definition_error::reason::dynamic_input_in_root } };
        return {};
    }

    template<class TInputTypes>
    constexpr std::size_t input_marker(const set_card_definition&) noexcept
    {
        return TInputTypes::template index_of<set_card_definition_input>();
    }
}

#endif
