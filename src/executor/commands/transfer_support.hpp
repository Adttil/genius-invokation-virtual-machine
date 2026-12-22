#ifndef GIVM_EXECUTOR_COMMANDS_TRANSFER_SUPPORT_HPP
#define GIVM_EXECUTOR_COMMANDS_TRANSFER_SUPPORT_HPP

#include "add_support.hpp"
#include "remove_support.hpp"

namespace givm::detail
{
    template<bool Fixed>
    inline execution_state execute_transfer_support(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn&)
    {
        const auto id = read_support_target<transfer_support, Fixed>(library, table, context, "transfer_support");
        const auto player = other_player(id.player_id());
        if(not has_support_space(std::as_const(table)[player]))
            return continue_execution;

        const auto support = table[id];
        table[player].add(support.definition_id(), support.state());
        support.erase();
        return continue_execution;
    }

    inline void compile(program_writer& writer, const transfer_support& command, compile_mode)
    {
        if(command.definition)
        {
            writer.write(execute_fn{ execute_transfer_support<true> });
            writer.write(command);
        }
        else writer.write(execute_fn{ execute_transfer_support<false> });
    }

    inline std::vector<transfer_support_error> check(
        const transfer_support& command, const definition_compile_context& context, program_kind kind)
    {
        return check_support_target(command, context, kind);
    }

    template<class TInputTypes>
    constexpr std::size_t input_marker(const transfer_support& command) noexcept
    {
        return command.definition ? std::size_t(-1) : TInputTypes::template index_of<transfer_support_input>();
    }
}

#endif
