#ifndef GIVM_DEFINITION_ANY_COMMAND_HPP
#define GIVM_DEFINITION_ANY_COMMAND_HPP

#include <cstddef>
#include <type_traits>
#include <utility>
#include <variant>

#include "../utils/type_list.hpp"
#include "commands.hpp"

namespace givm::detail
{
    using command_types = type_list<
        insert_deck_card,
        enter_character,
        shuffle_deck,
        set_active_character,
        swap_character_positions,
        set_character_element,
        select_active_character_both,
        draw_cards,
        return_hand_card,
        transfer_hand_card,
        swap_hand_cards,
        remove_hand_card,
        set_card_count,
        set_card_definition,
        add_card_status,
        set_card_status_state,
        modify_card_status_state,
        remove_card_status,
        create_hand_card,
        discard_hand_card,
        discard_deck_cards,
        add_support,
        set_support_state,
        set_support_definition,
        modify_support_state,
        remove_support,
        transfer_support,
        summon,
        add_summon,
        set_summon_state,
        set_summon_definition,
        modify_summon_state,
        remove_summon,
        trigger_end_phase,
        generate_combat_status,
        add_combat_status,
        set_combat_status_state,
        modify_combat_status_state,
        remove_combat_status,
        attach,
        set_attachment_state,
        modify_attachment_state,
        add_attachment,
        transfer_attachment,
        remove_attachment,
        replace_cards,
        replace_cards_both,
        start_round,
        begin_action,
        skip_action,
        use_skill,
        play_card,
        set_skill_state,
        set_skill_definition,
        set_energy,
        modify_energy,
        end_round,
        end_game,
        start_dice_roll_phase,
        reroll_dice,
        add_dice,
        remove_dice,
        convert_dice,
        start_battle,
        deal_damage,
        apply_element,
        heal,
        set_health,
        increase_max_health,
        return_response,
        defer_effect,
        defer_routine,
        select,
        end_segment,
        settle>;

    using command_input_types = decltype([]<class... T>(type_list<T...>)
    {
        return type_list_cat<decltype([]
        {
            if constexpr(requires { typename T::input_type; })
                return type_list<typename T::input_type>{};
            else
                return type_list<>{};
        }())...>{};
    }(command_types{}));
}

namespace givm
{
    class any_command
    {
    public:
        constexpr any_command() = default;

        template<class T> requires requires { detail::command_types::index_of<std::remove_cvref_t<T>>(); }
        constexpr any_command(T&& command) : value_{ std::forward<T>(command) }
        {}

        template<class T>
        constexpr bool holds() const noexcept { return std::holds_alternative<T>(value_); }

        template<class T>
        constexpr auto* get_if(this auto& self) noexcept { return std::get_if<T>(&self.value_); }

        template<class T>
        constexpr auto& get(this auto& self) { return std::get<T>(self.value_); }

        template<class F>
        constexpr decltype(auto) visit(this auto& self, F&& fn)
        {
            return std::visit(std::forward<F>(fn), self.value_);
        }

    private:
        detail::command_types::apply<std::variant> value_;
    };
}

#endif
