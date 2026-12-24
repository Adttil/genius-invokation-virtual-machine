#ifndef GIVM_EXECUTOR_COMMANDS_SETTLE_HPP
#define GIVM_EXECUTOR_COMMANDS_SETTLE_HPP

#include <givm/definition.hpp>
#include <givm/executor/command_input_error.hpp>
#include "../program_writer.hpp"
#include "../settlement.hpp"

namespace givm::detail
{
    inline void compile(program_writer& writer, const givm::settle& command, compile_mode)
    {
        compile_settlement(writer, begin_settlement, command.damage);
    }

    inline std::vector<settle_error> check(const givm::settle& command, const definition_compile_context&, program_kind)
    {
        if(command.damage > damage_summary_scope::segment) return { { command.damage } };
        return {};
    }
}

#endif
