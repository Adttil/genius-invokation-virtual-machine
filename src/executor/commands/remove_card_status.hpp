#ifndef GIVM_EXECUTOR_COMMANDS_REMOVE_CARD_STATUS_HPP
#define GIVM_EXECUTOR_COMMANDS_REMOVE_CARD_STATUS_HPP

#include "add_card_status.hpp"

namespace givm::detail
{
    inline execution_state execute_remove_card_status(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn&)
    {
        const auto input = get<0>(context.stack().top<remove_card_status_input>());
        context.stack().pop<remove_card_status_input>();
#ifndef NDEBUG
        debug_validate_entity(table, input.status, "remove_card_status", "status");
#endif
        input.status.visit([&](auto id)
        {
            const auto status = table[id];
            status.erase();
            rebuild_card_state(library, status.card());
        });
        return context.enter_next();
    }

    inline void compile(program_writer& writer, const remove_card_status&, compile_mode)
    {
        writer.write(execute_fn{ execute_remove_card_status });
    }

    inline std::vector<remove_card_status_error> check(
        const remove_card_status&, const definition_compile_context&, program_kind kind)
    {
        if(kind != program_kind::response)
            return { { remove_card_status_error::reason::dynamic_input_in_root } };
        return {};
    }

    template<class TInputTypes>
    constexpr std::size_t input_marker(const remove_card_status&) noexcept
    {
        return TInputTypes::template index_of<remove_card_status_input>();
    }
}

#endif
