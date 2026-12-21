#ifndef GIVM_EXECUTOR_COMMANDS_ATTACH_HPP
#define GIVM_EXECUTOR_COMMANDS_ATTACH_HPP

#include "../program_writer.hpp"

#include <vector>

#ifndef NDEBUG
#include "../debug_validation.hpp"
#endif

#include <utility>

#include "add_attachment.hpp"

namespace givm::detail
{
    template<bool IgnoreLimit>
    inline std::optional<execution_state> prepare_attachment_application(
        const definition_library& library, unrestricted_table& table, execution_context& context,
        random_fn& random, attach_input input, execution_position reapplication_resume)
    {
#ifndef NDEBUG
        debug_validate_entity(table, input.target, "attach", "target");
        debug_validate_definition(library, input.definition, "attach", "definition");
#endif
        if(library.is_control(input.definition) && library.is_control_immune(std::as_const(table)[input.target]))
            return std::nullopt;
        const auto definition = library[input.definition];
        if constexpr(not IgnoreLimit)
            input.state = clamp_attachment_state(input.state, definition.query(attachment_state_limit{}));
        for(const auto attachment : std::as_const(table)[input.target].attachments())
        {
            if(attachment.definition_id() != input.definition) continue;
            if(not definition.can_handle<this_attachment_reapply, entity_category::attachment>()) return std::nullopt;
            this_attachment_reapply event{ input.state };
            prepare_single_response(event, attachment.id(), table, context, reapplication_resume);
            if(not continue_single_response<this_attachment_reapply, attachment_id>(library, table, context, random)) return continue_execution;
            pop_single_response<this_attachment_reapply, attachment_id>(context);
            return std::nullopt;
        }
        apply_attachment_addition(library, table, context, { input.target, input.definition, input.state });
        return std::nullopt;
    }

    inline execution_state finish_attachment_reapplication(
        const definition_library& library, unrestricted_table& table, execution_context& context, random_fn& random)
    {
        if(not continue_single_response<this_attachment_reapply, attachment_id>(library, table, context, random)) return continue_execution;
        pop_single_response<this_attachment_reapply, attachment_id>(context);
        return context.advance(response_extent<this_attachment_reapply>);
    }

    template<bool Fixed, bool IgnoreLimit>
    execution_state execute_attachment_application(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn& random)
    {
        attach_input input;
        if constexpr(Fixed)
        {
            const auto& command = context.instruction_data<1, attachment_addition_data>(library);
            const auto player = command.player == relative_player::self
                ? table.state().self_player.get() : other_player(table.state().self_player.get());
#ifndef NDEBUG
            debug_validate_active_character(table, player, "attach");
#endif
            input = { *table[player].state().active_character, command.definition, command.state };
            context.advance(instruction_extent<1, attachment_addition_data>);
        }
        else
        {
            input = get<0>(context.stack().top<attach_input>());
            context.stack().pop<attach_input>();
            context.enter_next();
        }
        if(const auto state = prepare_attachment_application<IgnoreLimit>(library, table, context, random, input,
            context.position())) return *state;
        return context.advance(response_extent<this_attachment_reapply>);
    }

    inline void compile(program_writer& writer, const givm::attach& command, compile_mode)
    {
        if(command.definition)
        {
            writer.write(command.ignore_limit
                ? execute_fn{ execute_attachment_application<true, true> }
                : execute_fn{ execute_attachment_application<true, false> });
            writer.write(attachment_addition_data{
                command.player, command.definition.get<definition_category::attachment>(), command.state });
        }
        else
            writer.write(command.ignore_limit
                ? execute_fn{ execute_attachment_application<false, true> }
                : execute_fn{ execute_attachment_application<false, false> });
        compile_single_response<this_attachment_reapply, attachment_id>(writer, finish_attachment_reapplication);
    }
}

namespace givm::detail
{
    inline std::vector<attach::error_type> check(const attach& command, const definition_compile_context& context, program_kind kind)
    {
        using reason = attach::error_type::reason;
        std::vector<attach::error_type> errors;
        if(not command.definition)
        {
            if(kind != program_kind::response)
                errors.push_back({ .cause = reason::dynamic_input_in_root });
            return errors;
        }
        if(command.player != relative_player::self && command.player != relative_player::opponent)
            errors.push_back({ .cause = reason::invalid_player, .value = static_cast<std::size_t>(command.player) });
        if(command.definition.get<definition_category::attachment>().value() >= context.definition_count<definition_category::attachment>())
            errors.push_back({ .cause = reason::invalid_definition, .value = command.definition.get<definition_category::attachment>().value(), .limit = context.definition_count<definition_category::attachment>() });
        return errors;
    }
}


namespace givm::detail
{
    template<class TInputTypes>
    constexpr std::size_t input_marker(const attach& command) noexcept
    {
        return not command.definition ? TInputTypes::template index_of<attach::input_type>() : std::size_t(-1);
    }
}

#endif
