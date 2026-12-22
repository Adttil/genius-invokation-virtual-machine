#ifndef GIVM_EXECUTOR_COMMANDS_TRIGGER_END_PHASE_HPP
#define GIVM_EXECUTOR_COMMANDS_TRIGGER_END_PHASE_HPP

#include "remove_summon.hpp"
#include "../settlement.hpp"

namespace givm::detail
{
    template<bool Fixed>
    inline execution_state trigger_end_phase_execute(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn&)
    {
        if constexpr(Fixed)
        {
            const auto& command = context.instruction_data<1, trigger_end_phase>(library);
            const auto player = command.player == relative_player::self
                ? table.state().self_player.get() : other_player(table.state().self_player.get());
#ifndef NDEBUG
            debug_validate_required_entity(table, player, *command.definition, "trigger_end_phase", "summon");
#endif
            const auto summon = require_summon(table, player, *command.definition);
            context.advance(instruction_extent<1, trigger_end_phase>);
            append_single_event_record(context, summon, round_ended{});
            return continue_execution;
        }
        else
        {
            const auto summons = get<0>(context.stack().top<summon_id[]>());
#ifndef NDEBUG
            for(std::size_t index = 0; index != summons.size(); ++index)
                debug_validate_entity(table, summons[index], "trigger_end_phase", "summons[" + std::to_string(index) + "]");
#endif
            for(const auto summon : summons) append_single_event_record(context, summon, round_ended{});
            context.stack().pop<summon_id[]>();
            return context.enter_next();
        }
    }

    inline void compile(program_writer& writer, const givm::trigger_end_phase& command, compile_mode)
    {
        if(command.definition)
        {
            writer.write(execute_fn{ trigger_end_phase_execute<true> });
            writer.write(command);
        }
        else
        {
            writer.write(execute_fn{ trigger_end_phase_execute<false> });
        }
    }

    inline std::vector<trigger_end_phase::error_type> check(const trigger_end_phase& command,
        const definition_compile_context& context, program_kind kind)
    {
        using reason = trigger_end_phase::error_type::reason;
        std::vector<trigger_end_phase::error_type> errors;
        if(not command.definition)
        {
            if(kind != program_kind::response)
                errors.push_back({ .cause = reason::dynamic_input_in_root });
            return errors;
        }
        if(command.player != relative_player::self && command.player != relative_player::opponent)
            errors.push_back({ .cause = reason::invalid_player, .value = static_cast<std::size_t>(command.player) });
        if((*command.definition).value() >= context.definition_count<definition_category::summon>())
            errors.push_back({ .cause = reason::invalid_definition, .value = (*command.definition).value(), .limit = context.definition_count<definition_category::summon>() });
        return errors;
    }

    template<class TInputTypes>
    constexpr std::size_t input_marker(const trigger_end_phase& command) noexcept
    {
        return not command.definition ? TInputTypes::template index_of<trigger_end_phase::input_type>() : std::size_t(-1);
    }
}

#endif
