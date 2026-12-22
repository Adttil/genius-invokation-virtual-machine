#ifndef GIVM_EXECUTOR_COMMANDS_SET_SUMMON_DEFINITION_HPP
#define GIVM_EXECUTOR_COMMANDS_SET_SUMMON_DEFINITION_HPP

#include "../program_writer.hpp"
#ifndef NDEBUG
#include "../debug_validation.hpp"
#endif

#include <vector>

#include <givm/definition.hpp>
#include <givm/executor/compile_error.hpp>
#include <givm/executor/executor.hpp>

namespace givm::detail
{
    inline execution_state execute_set_summon_definition(
        [[maybe_unused]] const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn&)
    {
        const auto input = get<0>(context.stack().top<set_summon_definition_input>());
        context.stack().pop<set_summon_definition_input>();
#ifndef NDEBUG
        debug_validate_entity(table, input.summon, "set_summon_definition", "summon");
        debug_validate_definition(library, input.definition, "set_summon_definition", "definition");
#endif
        table[input.summon].set_definition(input.definition);
        return context.enter_next();
    }

    inline void compile(program_writer& writer, const set_summon_definition&, compile_mode)
    {
        writer.write(execute_fn{ execute_set_summon_definition });
    }

    inline std::vector<set_summon_definition_error> check(
        const set_summon_definition&, const definition_compile_context&, program_kind kind)
    {
        if(kind != program_kind::response)
            return { { set_summon_definition_error::reason::dynamic_input_in_root } };
        return {};
    }

    template<class TInputTypes>
    constexpr std::size_t input_marker(const set_summon_definition&) noexcept
    {
        return TInputTypes::template index_of<set_summon_definition_input>();
    }
}

#endif
