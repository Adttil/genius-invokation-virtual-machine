#ifndef GIVM_EXECUTOR_COMMANDS_SET_SUPPORT_STATE_HPP
#define GIVM_EXECUTOR_COMMANDS_SET_SUPPORT_STATE_HPP

#include "../program_writer.hpp"

#include <algorithm>
#include <vector>

#ifndef NDEBUG
#include "../debug_validation.hpp"
#endif

#include "add_support.hpp"
#include "remove_support.hpp"
#include <givm/macro_define.hpp>

namespace givm::detail
{
    inline execution_state change_support_state(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn& random, const set_support_state_input& input)
    {
        this_support_state_change event{ table[input.support].state(), input.state };
        table[input.support].state() = input.state;
        const auto support = std::as_const(table)[input.support];
        const auto definition = library[support.definition_id()];
        if(not definition.can_handle<this_support_state_change, entity_category::support>())
            return continue_execution;
        append_single_event_record(context, input.support, event);
        return continue_execution;
    }

    template<bool Fixed, bool IgnoreLimit>
    inline execution_state execute_support_state_change(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn& random)
    {
        set_support_state_input input;
        if constexpr(Fixed)
        {
            const auto& command = context.instruction_data<1, support_state_change_data>(library);
            const auto player = command.player == relative_player::self
                ? table.state().self_player.get() : other_player(table.state().self_player.get());
#ifndef NDEBUG
            debug_validate_required_entity(table, player, command.definition, "set_support_state", "support");
#endif
            input = { require_support(table, player, command.definition), command.state };
            context.advance(instruction_extent<1, support_state_change_data>);
        }
        else
        {
            input = get<0>(context.stack().top<set_support_state_input>());
            context.stack().pop<set_support_state_input>();
            context.enter_next();
        }
#ifndef NDEBUG
        debug_validate_entity(table, input.support, "set_support_state", "support");
#endif
        const bool valid = static_cast<bool>(table[input.support]);
        GIVM_ASSERT(valid);
        [[assume(valid)]];
        if constexpr(not IgnoreLimit)
        {
            const auto current = table[input.support].state();
            const auto limit = library[table[input.support].definition_id()].query(support_state_limit{});
            input.state = {
                std::min(input.state.count, std::max(current.count, limit.count)),
                std::min(input.state.round_usages, std::max(current.round_usages, limit.round_usages))
            };
        }
        return change_support_state(library, table, context, random, input);
    }

    inline void compile(program_writer& writer, const givm::set_support_state& command, compile_mode)
    {
        if(command.definition)
        {
            writer.write(command.ignore_limit
                ? execute_fn{ execute_support_state_change<true, true> }
                : execute_fn{ execute_support_state_change<true, false> });
            writer.write(support_state_change_data{
                command.player, command.definition.get<definition_category::support>(), command.state });
        }
        else
            writer.write(command.ignore_limit
                ? execute_fn{ execute_support_state_change<false, true> }
                : execute_fn{ execute_support_state_change<false, false> });
    }
}

namespace givm::detail
{
    inline std::vector<set_support_state::error_type> check(const set_support_state& command,
        const definition_compile_context& context, program_kind kind)
    {
        using reason = set_support_state::error_type::reason;
        std::vector<set_support_state::error_type> errors;
        if(not command.definition)
        {
            if(kind != program_kind::response)
                errors.push_back({ .cause = reason::dynamic_input_in_root });
            return errors;
        }
        if(command.player != relative_player::self && command.player != relative_player::opponent)
            errors.push_back({ .cause = reason::invalid_player, .value = static_cast<std::size_t>(command.player) });
        if(command.definition.get<definition_category::support>().value() >= context.definition_count<definition_category::support>())
            errors.push_back({ .cause = reason::invalid_definition, .value = command.definition.get<definition_category::support>().value(), .limit = context.definition_count<definition_category::support>() });
        return errors;
    }
}

#include <givm/macro_undef.hpp>

namespace givm::detail
{
    template<class TInputTypes>
    constexpr std::size_t input_marker(const set_support_state& command) noexcept
    {
        return not command.definition ? TInputTypes::template index_of<set_support_state::input_type>() : std::size_t(-1);
    }
}

#endif
