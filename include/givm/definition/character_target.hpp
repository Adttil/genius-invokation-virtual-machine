#ifndef GIVM_DEFINITION_CHARACTER_TARGET_HPP
#define GIVM_DEFINITION_CHARACTER_TARGET_HPP

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <variant>

#include "../table.hpp"
#include "../enums/relative_player.hpp"

namespace givm
{
    enum class character_selection : std::uint8_t
    {
        character,
        others,
        all,
        prioritized
    };

    struct relative_character_target
    {
        relative_player player = relative_player::self;
        std::int32_t offset = 0;
        character_selection selection = character_selection::character;
    };

    namespace detail
    {
        template<bool SkipDefeated>
        constexpr optional_character_id resolve_relative_character(
            const table& table, player_id self, relative_character_target target)
        {
            const auto player = table[target.player == relative_player::self ? self : other_player(self)];
            const auto characters = player.characters<false>();
            const auto count = characters.size();
            if(count == 0) return nullptr;

            const auto active_id = player.state().active_character;
            if(not active_id) return nullptr;
            const auto active = table[*active_id];
            if(target.offset == 0 && active && (not SkipDefeated || (active.state().alive && active.state().health != 0)))
                return active_id;
            const auto shift = static_cast<std::int64_t>(target.offset) % static_cast<std::int64_t>(count);
            const auto normalized = shift < 0 ? count - static_cast<std::size_t>(-shift)
                                             : static_cast<std::size_t>(shift);
            auto index = active.state().position + normalized;
            if(index >= count) index -= count;
            for(std::size_t visited = 0; visited != count; ++visited)
            {
                const auto character = characters[index];
                if(character)
                {
                    if constexpr(SkipDefeated)
                    {
                        if(character.state().alive && character.state().health != 0) return character.id();
                    }
                    else return character.id();
                }
                if(++index == count) index = 0;
            }
            return nullptr;
        }
    }

    class character_target
    {
        struct absolute_target
        {
            character_id id;
            character_selection selection;
        };

    public:
        constexpr character_target() noexcept = default;
        constexpr character_target(character_id id, character_selection selection = character_selection::character) noexcept
        : value_{ absolute_target{ id, selection } }
        {}
        constexpr character_target(relative_character_target target) noexcept : value_{ target } {}

        constexpr const character_id* absolute() const noexcept
        {
            const auto* target = std::get_if<absolute_target>(&value_);
            return target ? &target->id : nullptr;
        }

        constexpr const relative_character_target* relative() const noexcept
        {
            return std::get_if<relative_character_target>(&value_);
        }

        constexpr character_selection selection() const noexcept
        {
            if(const auto* target = relative()) return target->selection;
            return std::get_if<absolute_target>(&value_)->selection;
        }

        constexpr optional_character_id resolve(const table& table, player_id self) const
        {
            if(const auto* id = absolute())
            {
                if(selection() != character_selection::prioritized) return *id;
                const auto characters = table[id->player_id()].characters<false>();
                auto index = table[*id].state().position;
                for(std::size_t i = 0; i != characters.size(); ++i)
                {
                    const auto character = characters[index];
                    if(character && character.state().alive && character.state().health != 0) return character.id();
                    if(++index == characters.size()) index = 0;
                }
                return nullptr;
            }
            const auto target = *relative();
            if(target.selection == character_selection::prioritized)
                return detail::resolve_relative_character<true>(table, self, target);
            return detail::resolve_relative_character<false>(table, self, target);
        }

        constexpr optional_character_id resolve(const auto& context) const
        {
            if constexpr(std::same_as<std::remove_cvref_t<decltype(context.entity())>, player_view>)
                return resolve(context.table(), context.entity().id());
            else return resolve(context.table(), context.entity().player().id());
        }

    private:
        std::variant<absolute_target, relative_character_target> value_;
    };
}

#endif
