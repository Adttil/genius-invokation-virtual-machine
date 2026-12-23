#ifndef GIVM_EXECUTOR_COMMANDS_DEFER_ROUTINE_HPP
#define GIVM_EXECUTOR_COMMANDS_DEFER_ROUTINE_HPP

#include "../settlement.hpp"
#ifndef NDEBUG
#include "../debug_validation.hpp"
#endif

namespace givm::detail
{
    inline execution_state execute_defer_routine(
        const definition_library& library, unrestricted_table& table, execution_context& context, random_fn&)
    {
        const auto& input = get<0>(context.stack().top<defer_routine_input>());
#ifndef NDEBUG
        debug_validate_routine_arguments(table, input.player, input.source, input.targets, "defer_routine");
        debug_validate_routine(library, input.call, "defer_routine", "call");
#endif
        append_single_event_record(context, input.player, this_routine_call{ input.call, input.source, input.targets });
        context.stack().pop<defer_routine_input>();
        return context.enter_next();
    }

    inline void compile(program_writer& writer, const defer_routine&, compile_mode)
    {
        writer.write(execute_fn{ execute_defer_routine });
    }

    inline std::vector<defer_routine_error> check(
        const defer_routine&, const definition_compile_context&, program_kind kind)
    {
        if(kind != program_kind::effect)
            return { { defer_routine_error::reason::dynamic_input_in_root } };
        return {};
    }

    template<class TInputTypes>
    constexpr std::size_t input_marker(const defer_routine&) noexcept
    {
        return TInputTypes::template index_of<defer_routine_input>();
    }
}

#endif
