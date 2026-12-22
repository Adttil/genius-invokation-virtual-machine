#ifndef GIVM_EXECUTOR_COMMANDS_SET_CARD_COUNT_HPP
#define GIVM_EXECUTOR_COMMANDS_SET_CARD_COUNT_HPP

#include "../broadcast.hpp"
#ifndef NDEBUG
#include "../debug_validation.hpp"
#endif

namespace givm::detail
{
    inline execution_state execute_set_card_count(
        const definition_library&, unrestricted_table& table,
        execution_context& context, random_fn&)
    {
        const auto input = get<0>(context.stack().top<set_card_count_input>());
        context.stack().pop<set_card_count_input>();
#ifndef NDEBUG
        debug_validate_entity(table, input.card, "set_card_count", "card");
#endif
        input.card.visit([&](auto id) { table[id].state().count = input.count; });
        return context.enter_next();
    }

    inline void compile(program_writer& writer, const set_card_count&, compile_mode)
    {
        writer.write(execute_fn{ execute_set_card_count });
    }

    inline std::vector<set_card_count_error> check(
        const set_card_count&, const definition_compile_context&, program_kind kind)
    {
        if(kind != program_kind::response)
            return { { set_card_count_error::reason::dynamic_input_in_root } };
        return {};
    }

    template<class TInputTypes>
    constexpr std::size_t input_marker(const set_card_count&) noexcept
    {
        return TInputTypes::template index_of<set_card_count_input>();
    }
}

#endif
