#ifndef GIVM_EXECUTOR_COMMANDS_USE_SKILL_HPP
#define GIVM_EXECUTOR_COMMANDS_USE_SKILL_HPP

#include "../program_writer.hpp"

#include <vector>

#include <utility>

#include "../broadcast.hpp"
#include <givm/definition.hpp>
#ifndef NDEBUG
#include "../debug_validation.hpp"
#endif

#include <givm/macro_define.hpp>

namespace givm::detail
{
    inline void begin_character_skill(player_state& state)
    {
        state.plunging = state.plunging == plunging_status::eligible
            ? plunging_status::consuming : plunging_status::none;
    }

    inline void finish_character_skill(player_state& state)
    {
        if(state.plunging == plunging_status::consuming) state.plunging = plunging_status::consumed;
        else if(state.plunging == plunging_status::consumed) state.plunging = plunging_status::none;
    }

    template<bool ActionSelection>
    inline execution_state finish_skill_effect(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn& random)
    {
        if(not continue_single_response<this_skill_use, skill_id>(library, table, context, random)) return continue_execution;
        pop_single_response<this_skill_use, skill_id>(context);
        const auto event = get<0>(context.stack().top<skill_used>());
        context.stack().pop<skill_used>();
        finish_character_skill(table[event.skill.character_id().player_id()].state());
        append_event_record(context, event);
        if constexpr(ActionSelection) context.stack().push(event.speed);
        return context.advance(response_extent<this_skill_use>);
    }

    template<bool ActionSelection>
    inline execution_state broadcast_skill_will_be_used(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn& random)
    {
        if(not continue_broadcast<skill_will_be_used>(library, table, context, random))
            return continue_execution;
        const auto event = get<0>(context.stack().top<skill_will_be_used, response_return>());
#ifndef NDEBUG
        if(event.speed != action_speed::fast && event.speed != action_speed::combat)
            throw command_input_error{ "use_skill", invalid_enum_argument{ "speed", static_cast<std::size_t>(event.speed) } };
#endif
        pop_broadcast<skill_will_be_used>(context);
        begin_character_skill(table[event.skill.character_id().player_id()].state());
        const auto flags = library.using_skill_flags(std::as_const(table)[event.skill.character_id().player_id()], event.definition_id);
        context.advance(response_extent<skill_will_be_used>);
        context.stack().push(skill_used{
            .skill = event.skill, .definition_id = event.definition_id, .targets = event.targets, .speed = event.speed,
            .effect_cancelled = event.effect_cancelled
        });
        prepare_single_response(this_skill_use{
            .skill = event.skill, .definition_id = event.definition_id, .flags = flags, .targets = event.targets
        }, event.skill, event.definition_id, table, context, context.position(), response_filter::active, not event.effect_cancelled);
        return finish_skill_effect<ActionSelection>(library, table, context, random);
    }

    inline optional_skill_id resolve_skill(const definition_library& library, const unrestricted_table& table,
        const use_skill_input& input)
    {
        const auto player = input.source.player_id();
        const auto active = table[player].state().active_character;
        if(not active) return {};
        const auto character = table[*active];
        if(not character.state().alive || library.is_controlled(character)) return {};
        if(input.source.holds<skill_id>())
        {
            const auto id = input.source.get<skill_id>();
            if(id.character_id() != *active || not table[id]) return {};
            return id;
        }
        for(auto skill : character.skills())
        {
            if(input.definition ? skill.definition_id() == *input.definition
                : library.skill_flags(skill.definition_id()).contains(skill_flag_bits::normal_attack))
                return skill.id();
        }
        return {};
    }

    template<bool Fixed>
    inline execution_state prepare_skill_command(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn& random)
    {
        use_skill_input input;
        if constexpr(Fixed)
        {
            const auto& command = context.instruction_data<1, use_skill>(library);
#ifndef NDEBUG
            debug_validate_entity(table, table.state().self_player.get(), "use_skill", "self_player");
#endif
            input.source = command.player == relative_player::self
                ? table.state().self_player.get() : other_player(table.state().self_player.get());
            input.definition = command.definition;
            context.advance(instruction_extent<1, use_skill>);
        }
        else
        {
            input = get<0>(context.stack().top<use_skill_input>());
#ifndef NDEBUG
            debug_validate_entity(table, input.source, "use_skill", "source", true);
            if(input.definition) debug_validate_definition(library, *input.definition, "use_skill", "definition");
#endif
            context.stack().pop<use_skill_input>();
            context.enter_next();
        }
        const auto skill = resolve_skill(library, table, input);
        if(not skill || not library[table[*skill].definition_id()].can_handle<this_skill_use, entity_category::skill>())
            return context.advance(response_extent<skill_will_be_used> + response_extent<this_skill_use>);
        prepare_broadcast(library, skill_will_be_used{
            .skill = *skill, .definition_id = table[*skill].definition_id(),
            .flags = library.using_skill_flags(std::as_const(table)[*skill]),
            .targets = input.targets, .speed = action_speed::fast
        }, table, context.stack(), context.position());
        return broadcast_skill_will_be_used<false>(library, table, context, random);
    }

    inline void compile(program_writer& writer, const givm::use_skill& command, compile_mode)
    {
        if(command.definition || command.normal_attack)
        {
            writer.write(execute_fn{ prepare_skill_command<true> });
            writer.write(command);
        }
        else
            writer.write(execute_fn{ prepare_skill_command<false> });
        compile_broadcast<skill_will_be_used>(writer, broadcast_skill_will_be_used<false>);
        compile_single_response<this_skill_use, skill_id>(writer, finish_skill_effect<false>);
    }
}

namespace givm::detail
{
    inline std::vector<use_skill::error_type> check(const use_skill& command, const definition_compile_context& context, program_kind kind)
    {
        using reason = use_skill::error_type::reason;
        std::vector<use_skill::error_type> errors;
        if(not command.definition && not command.normal_attack)
        {
            if(kind != program_kind::effect)
                errors.push_back({ .cause = reason::dynamic_input_in_root });
            return errors;
        }
        if(command.player != relative_player::self && command.player != relative_player::opponent)
            errors.push_back({ .cause = reason::invalid_player, .value = static_cast<std::size_t>(command.player) });
        if(command.definition && command.normal_attack)
            errors.push_back({ .cause = reason::conflicting_skill_selection });
        if(command.definition && command.definition.get<definition_category::skill>().value() >= context.definition_count<definition_category::skill>())
            errors.push_back({ .cause = reason::invalid_definition, .value = command.definition.get<definition_category::skill>().value(), .limit = context.definition_count<definition_category::skill>() });
        return errors;
    }
}

#include <givm/macro_undef.hpp>

namespace givm::detail
{
    template<class TInputTypes>
    constexpr std::size_t input_marker(const use_skill& command) noexcept
    {
        return not command.definition && not command.normal_attack ? TInputTypes::template index_of<use_skill::input_type>() : std::size_t(-1);
    }
}

#endif
