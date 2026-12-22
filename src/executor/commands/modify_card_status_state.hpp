#ifndef GIVM_EXECUTOR_COMMANDS_MODIFY_CARD_STATUS_STATE_HPP
#define GIVM_EXECUTOR_COMMANDS_MODIFY_CARD_STATUS_STATE_HPP

#include "add_card_status.hpp"

namespace givm::detail
{
    inline execution_state execute_modify_card_status_state(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn&)
    {
        const auto input = get<0>(context.stack().top<modify_card_status_state_input>());
        context.stack().pop<modify_card_status_state_input>();
#ifndef NDEBUG
        debug_validate_entity(table, input.status, "modify_card_status_state", "status");
#endif
        input.status.visit([&](auto id)
        {
            const auto status = table[id];
            status.state().count = adjusted_card_status_count(status.state().count, input.count);
            rebuild_card_state(library, status.card());
        });
        return context.enter_next();
    }

    inline void compile(program_writer& writer, const modify_card_status_state&, compile_mode)
    {
        writer.write(execute_fn{ execute_modify_card_status_state });
    }

    inline std::vector<modify_card_status_state_error> check(
        const modify_card_status_state&, const definition_compile_context&, program_kind kind)
    {
        if(kind != program_kind::response)
            return { { modify_card_status_state_error::reason::dynamic_input_in_root } };
        return {};
    }

    template<class TInputTypes>
    constexpr std::size_t input_marker(const modify_card_status_state&) noexcept
    {
        return TInputTypes::template index_of<modify_card_status_state_input>();
    }
}

#endif
