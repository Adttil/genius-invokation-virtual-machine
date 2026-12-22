#ifndef GIVM_EXECUTOR_CHARACTER_TARGET_HPP
#define GIVM_EXECUTOR_CHARACTER_TARGET_HPP

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include <givm/definition.hpp>
#ifndef NDEBUG
#include "debug_validation.hpp"
#endif

#include <givm/macro_define.hpp>

namespace givm::detail
{
#ifndef NDEBUG
    inline void debug_validate_relative_character_target(const unrestricted_table& table, relative_character_target target,
        std::string_view command, std::string_view field)
    {
        if(target.player != relative_player::self && target.player != relative_player::opponent)
            throw command_input_error{ command, invalid_enum_argument{ std::string{ field } + ".player", static_cast<std::size_t>(target.player) } };
        if(target.selection != character_selection::character && target.selection != character_selection::others
            && target.selection != character_selection::all && target.selection != character_selection::prioritized)
            throw command_input_error{ command, invalid_enum_argument{ std::string{ field } + ".selection", static_cast<std::size_t>(target.selection) } };
        debug_validate_entity(table, table.state().self_player.get(), command, "self_player");
        const auto player = target.player == relative_player::self ? table.state().self_player.get() : other_player(table.state().self_player.get());
        if(const auto active = table[player].state().active_character)
        {
            debug_validate_entity(table, *active, command, "active_character", true);
            if(active.get().player_id() != player)
                throw command_input_error{ command, invalid_entity_relation{ "active_character", invalid_entity_relation::reason::inactive_character } };
        }
    }

    inline void debug_validate_character_target(const unrestricted_table& table, const character_target& target,
        std::string_view command, std::string_view field)
    {
        if(const auto* id = target.absolute())
        {
            debug_validate_entity(table, *id, command, field, true);
            if(target.selection() > character_selection::prioritized)
                throw command_input_error{ command, invalid_enum_argument{
                    std::string{ field } + ".selection", static_cast<std::size_t>(target.selection()) } };
        }
        else debug_validate_relative_character_target(table, *target.relative(), command, field);
    }
#endif

    template<bool SkipDefeated>
    inline optional_entity_id<entity_category::character> resolve_character_target(
        const unrestricted_table& table, relative_character_target target)
    {
#ifndef NDEBUG
        debug_validate_relative_character_target(table, target, "relative_character_target", "target");
#endif
        return resolve_relative_character<SkipDefeated>(table, table.state().self_player.get(), target);
    }

    inline optional_entity_id<entity_category::character> resolve_damage_target(
        const unrestricted_table& table, relative_character_target target)
    {
        if(target.selection == character_selection::prioritized) return resolve_character_target<true>(table, target);
        return resolve_character_target<false>(table, target);
    }

    inline void for_each_group_target(const auto& anchor, character_selection selection, auto&& visit)
    {
        const auto characters = anchor.player().template characters<false>();
        const auto count = characters.size();
        auto position = anchor.state().position;
        const auto skip_anchor = selection == character_selection::others;
        if(skip_anchor && ++position == count) position = 0;
        for(std::size_t remaining = count - skip_anchor; remaining != 0; --remaining)
        {
            visit(characters[position]);
            if(++position == count) position = 0;
        }
    }

    inline std::vector<character_id> collect_character_targets(const unrestricted_table& table,
        character_id anchor, character_selection selection, bool include_defeated = false)
    {
        std::vector<character_id> targets;
        const auto first = table[anchor];
        if(selection == character_selection::character || selection == character_selection::prioritized)
        {
            if(first && (include_defeated || first.state().alive)) targets.push_back(anchor);
            return targets;
        }
        for_each_group_target(first, selection, [&](const auto character)
        {
            if(character && (include_defeated || character.state().alive))
                targets.push_back(character.id());
        });
        return targets;
    }
}

#include <givm/macro_undef.hpp>
#endif
