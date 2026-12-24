#ifndef GIVM_DEFINITION_EVENTS_HPP
#define GIVM_DEFINITION_EVENTS_HPP

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <iterator>
#include <memory>

#include "../table.hpp"
#include "../utils/stack.hpp"
#include "../enums/action_speed.hpp"
#include "../enums/event_category.hpp"
#include "../enums/damage_flags.hpp"
#include "../enums/skill_flags.hpp"
#include "../enums/damage_type.hpp"
#include "../enums/element.hpp"
#include "../enums/element_application_cause.hpp"
#include "../enums/element_aura.hpp"
#include "../enums/elemental_dice.hpp"
#include "../enums/elemental_reaction.hpp"
#include "character_target.hpp"

namespace givm
{
    // For bug in Clang22锛歨ttps://github.com/llvm/llvm-project/issues/59624
#define GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(type) type& operator=(const type&) = delete

    struct history_summary_initialization
    {
        static constexpr event_category category = event_category::normal;
    };

    // Round-flow events.
    struct action_phase_started
    {
        static constexpr event_category category = event_category::normal;
    };

    struct battle_started
    {
        static constexpr event_category category = event_category::normal;
    };

    struct round_started
    {
        static constexpr event_category category = event_category::normal;
    };

    struct before_action
    {
        static constexpr event_category category = event_category::normal;
    };

    struct round_end_declared
    {
        static constexpr event_category category = event_category::normal;
    };

    struct round_ended
    {
        static constexpr event_category category = event_category::normal;
    };

    // Dice and fixed-resource events.
    struct dice_roll_preparation
    {
        static constexpr event_category category = event_category::immediate;
        const std::uint32_t count;
        std::array<dice_counts, 2> fixed_dice{};
        std::array<std::uint32_t, 2> reroll_count{ 1, 1 };
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(dice_roll_preparation);
    };

    struct dice_added
    {
        static constexpr event_category category = event_category::normal;
        const player_id player;
        const dice_counts dice;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(dice_added);
    };

    struct dice_removed
    {
        static constexpr event_category category = event_category::normal;
        const player_id player;
        const dice_counts dice;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(dice_removed);
    };

    struct changing_energy
    {
        static constexpr event_category category = event_category::immediate;
        const character_id target;
        std::int64_t delta;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(changing_energy);
    };

    struct energy_changed
    {
        static constexpr event_category category = event_category::normal;
        const character_id target;
        const std::uint32_t previous;
        const std::uint32_t current;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(energy_changed);
    };

    // Action quotes. Empty target slots hold the null category.
    using action_target_id = variant_entity_id<entity_category::null, entity_category::character,
        entity_category::support, entity_category::summon>;
    using action_targets = std::array<action_target_id, 2>;

    constexpr std::size_t action_target_count(const action_targets& targets) noexcept
    {
        return not targets[0] ? 0 : not targets[1] ? 1 : 2;
    }

    struct cost_of_switch
    {
        static constexpr event_category category = event_category::preview;
        const character_id target;
        action_cost_requirement requirement;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(cost_of_switch);
    };

    struct cost_of_card
    {
        static constexpr event_category category = event_category::preview;
        const hand_card_id card;
        const action_targets targets{};
        action_cost_requirement requirement;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(cost_of_card);
    };

    struct cost_of_skill
    {
        static constexpr event_category category = event_category::preview;
        const skill_id skill;
        const skill_flags flags{};
        const action_targets targets{};
        action_cost_requirement requirement;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(cost_of_skill);
    };

    struct cost_of_technique
    {
        static constexpr event_category category = event_category::preview;
        const attachment_id technique;
        const action_targets targets{};
        action_cost_requirement requirement;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(cost_of_technique);
    };

    // Card-zone and candidate events.
    struct card_status_added
    {
        static constexpr event_category category = event_category::normal;
        const card_id card;
        const card_status_definition_id definition_id;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(card_status_added);
    };

    struct hand_card_added
    {
        static constexpr event_category category = event_category::normal;
        const hand_card_id card;
        const bool overflow = false;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(hand_card_added);
    };

    struct card_drawn
    {
        static constexpr event_category category = event_category::normal;
        const hand_card_id card;
        const bool overflow = false;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(card_drawn);
    };

    struct this_hand_card_discard
    {
        static constexpr event_category category = event_category::normal;
    };

    struct this_deck_card_discard
    {
        static constexpr event_category category = event_category::normal;
    };

    struct hand_card_discarded
    {
        static constexpr event_category category = event_category::normal;
        const hand_card_id card;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(hand_card_discarded);
    };

    struct deck_card_discarded
    {
        static constexpr event_category category = event_category::normal;
        const deck_card_id card;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(deck_card_discarded);
    };

    // Elemental tuning events.
    struct elemental_tuning_modification
    {
        static constexpr event_category category = event_category::immediate;
        const hand_card_id card;
        const elemental_dice from;
        elemental_dice to;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(elemental_tuning_modification);
    };

    struct elemental_tuning_completed
    {
        static constexpr event_category category = event_category::normal;
        const hand_card_id card;
        const elemental_dice from;
        const elemental_dice to;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(elemental_tuning_completed);
    };

    // Playing-card events.

    struct this_card_play
    {
        static constexpr event_category category = event_category::normal;
        const hand_card_id card;
        const action_targets targets;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(this_card_play);
    };

    struct card_will_be_played
    {
        static constexpr event_category category = event_category::immediate;
        const hand_card_id card;
        const definition_id<definition_category::card> definition_id;
        const action_targets targets;
        const action_speed speed;
        bool effect_cancelled = false;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(card_will_be_played);
    };

    struct card_played
    {
        static constexpr event_category category = event_category::normal;
        const hand_card_id card;
        const definition_id<definition_category::card> definition_id;
        const action_targets targets;
        const action_speed speed;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(card_played);
    };

    struct active_character_changed
    {
        static constexpr event_category category = event_category::normal;
        const character_id current;
        const optional_character_id previous{};
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(active_character_changed);
    };

    // Skill events.

    struct this_skill_use
    {
        static constexpr event_category category = event_category::normal;
        const skill_id skill;
        const skill_definition_id definition_id;
        const skill_flags flags{};
        const action_targets targets;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(this_skill_use);
    };

    struct skill_will_be_used
    {
        static constexpr event_category category = event_category::immediate;
        const skill_id skill;
        const skill_definition_id definition_id;
        const skill_flags flags{};
        const action_targets targets;
        action_speed speed;
        bool effect_cancelled = false;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(skill_will_be_used);
    };

    struct skill_used
    {
        static constexpr event_category category = event_category::normal;
        const skill_id skill;
        const skill_definition_id definition_id;
        const action_targets targets;
        const action_speed speed;
        const bool effect_cancelled;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(skill_used);
    };

    // Technique events.

    struct this_technique_use
    {
        static constexpr event_category category = event_category::normal;
        const attachment_id technique;
        const action_targets targets;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(this_technique_use);
    };

    struct technique_will_be_used
    {
        static constexpr event_category category = event_category::immediate;
        const attachment_id technique;
        const action_targets targets;
        action_speed speed;
        bool effect_cancelled = false;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(technique_will_be_used);
    };

    struct technique_used
    {
        static constexpr event_category category = event_category::normal;
        const attachment_id technique;
        const action_targets targets;
        const action_speed speed;
        const bool effect_cancelled;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(technique_used);
    };

    struct this_action_replacement
    {
        static constexpr event_category category = event_category::normal;
        const attachment_id attachment;
        const skill_flags flags{};
        action_speed speed = action_speed::combat;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(this_action_replacement);
    };

    // Damage events.
    using damage_source_id =
        variant_entity_id<entity_category::hand_card, entity_category::deck_card, entity_category::hand_card_status, entity_category::deck_card_status, entity_category::support, entity_category::summon, entity_category::combat_status, entity_category::character, entity_category::skill, entity_category::attachment>;

    constexpr optional_character_id skill_damage_character(damage_source_id source, damage_flags flags) noexcept
    {
        if(not flags.contains(damage_flag_bits::skill_damage)) return {};
        if(source.holds<character_id>()) return source.get<character_id>();
        if(source.holds<skill_id>()) return source.get<skill_id>().character_id();
        if(source.holds<attachment_id>()) return source.get<attachment_id>().character_id();
        return {};
    }

    struct damage_preparation
    {
        static constexpr event_category category = event_category::immediate;
        damage_source_id source;
        character_id target;
        const std::uint32_t value;
        const std::uint16_t multiplier_numerator = 1;
        const std::uint16_t multiplier_denominator = 1;
        damage_type type;
        damage_flags flags;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(damage_preparation);
    };

    struct damage_calculation
    {
        static constexpr event_category category = event_category::immediate;
        const damage_source_id source;
        const character_id target;
        std::uint32_t value;
        std::uint16_t multiplier_numerator = 1;
        std::uint16_t multiplier_denominator = 1;
        const damage_type type;
        const damage_flags flags;
        const optional_reaction_id reaction{};
        const element_aura reacted_aura = element_aura::none;
        bool cancel_reaction_bonus = false;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(damage_calculation);
    };

    struct damage_effect
    {
        static constexpr event_category category = event_category::immediate;
        const damage_source_id source;
        const character_id target;
        std::uint32_t value;
        const damage_type type;
        const damage_flags flags;
        const optional_reaction_id reaction{};
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(damage_effect);
    };

    struct damage_hit
    {
        damage_source_id source;
        character_id target;
        std::uint32_t value;
        damage_type type;
        damage_flags flags;
        optional_reaction_id reaction{};
        bool defeated = false;
    };

    namespace detail
    {
        struct damage_notice;

        struct damage_total
        {
            std::size_t first;
            std::size_t count = 1;
            std::size_t offsets = 0;
            std::uint32_t value = 0;
            damage_type_mask type;
            damage_flags flags;
            elemental_reaction_mask reaction;

            void add(const damage_hit& hit) noexcept
            {
                value += std::min(hit.value, std::numeric_limits<std::uint32_t>::max() - value);
                type |= hit.type;
                flags |= hit.flags;
                if(hit.reaction) reaction |= hit.reaction.get().slot();
            }
        };
    }

    class damage_hits_view
    {
        friend struct detail::damage_notice;
        friend class settlement_writer;

        // A settlement callback may grow the record stack between uses of this view.
        const frame_stack* records_ = nullptr;
        std::size_t total_ = 0;

        damage_hits_view(const frame_stack& records, std::size_t total) noexcept
        : records_{ &records }, total_{ total }
        {}

        const detail::damage_total& data() const noexcept
        {
            return *std::launder(reinterpret_cast<const detail::damage_total*>(records_->data() + total_));
        }

        std::size_t offsets() const noexcept
        {
            return data().count == 1 ? total_ + offsetof(detail::damage_total, first) : data().offsets;
        }

    public:
        class iterator
        {
            friend class damage_hits_view;

            const frame_stack* records_ = nullptr;
            std::size_t offset_ = 0;

            iterator(const frame_stack* records, std::size_t offset) noexcept
            : records_{ records }, offset_{ offset }
            {}

        public:
            using iterator_category = std::forward_iterator_tag;
            using value_type = damage_hit;
            using difference_type = std::ptrdiff_t;

            iterator() noexcept = default;

            const damage_hit& operator*() const noexcept
            {
                const auto base = records_->data();
                const auto offset = *std::launder(reinterpret_cast<const std::size_t*>(base + offset_));
                return *std::launder(reinterpret_cast<const damage_hit*>(base + offset));
            }

            const damage_hit* operator->() const noexcept { return &**this; }
            iterator& operator++() noexcept { offset_ += sizeof(std::size_t); return *this; }
            iterator operator++(int) noexcept { auto old = *this; ++*this; return old; }
            friend bool operator==(iterator, iterator) noexcept = default;
        };

        damage_hits_view() noexcept = default;
        std::size_t size() const noexcept { return records_ ? data().count : 0; }
        bool empty() const noexcept { return records_ == nullptr; }
        const damage_hit& operator[](std::size_t index) const noexcept
        {
            return *iterator{ records_, offsets() + index * sizeof(std::size_t) };
        }
        const damage_hit& front() const noexcept { return (*this)[0]; }
        iterator begin() const noexcept { return { records_, records_ ? offsets() : 0 }; }
        iterator end() const noexcept { return { records_, records_ ? offsets() + data().count * sizeof(std::size_t) : 0 }; }
    };

    struct after_damage
    {
        static constexpr event_category category = event_category::normal;
        const damage_source_id source;
        const character_id target;
        const std::uint32_t value;
        const damage_type_mask type;
        const damage_flags flags;
        const elemental_reaction_mask reaction{};
        const bool defeated = false;
        const damage_flags first_flags{};
        const damage_hits_view hits{};

        after_damage with_defeated(bool result) const noexcept
        {
            return { source, target, value, type, flags, reaction, result, first_flags, hits };
        }

        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(after_damage);
    };

    using effect_source_id = variant_entity_id<entity_category::hand_card, entity_category::deck_card, entity_category::hand_card_status, entity_category::deck_card_status, entity_category::support, entity_category::summon, entity_category::combat_status, entity_category::character, entity_category::skill, entity_category::attachment>;

    using routine_argument_id = variant_definition_id<definition_category::null, definition_category::card,
        definition_category::card_status, definition_category::support, definition_category::summon,
        definition_category::combat_status, definition_category::character, definition_category::skill,
        definition_category::attachment, definition_category::history_summary, definition_category::reaction,
        definition_category::routine>;

    struct routine_call
    {
        routine_definition_id routine;
        routine_argument_id definition{};
        std::uint32_t counter = 0;
    };

    struct this_routine_call
    {
        static constexpr event_category category = event_category::normal;
        const routine_call call;
        const effect_source_id source;
        const action_targets targets{};
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(this_routine_call);
    };

    struct selected
    {
        static constexpr event_category category = event_category::normal;
        const player_id player;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(selected);
    };

    // Healing events.
    enum class healing_kind : std::uint8_t
    {
        normal,
        prevent_defeat,
        revive,
        distribution,
        increase_max_health
    };

    struct healing_preparation
    {
        static constexpr event_category category = event_category::immediate;
        const effect_source_id source;
        const character_id target;
        const std::uint32_t expected_value;
        const healing_kind kind;
        bool cancelled = false;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(healing_preparation);
    };

    struct healing
    {
        static constexpr event_category category = event_category::immediate;
        const effect_source_id source;
        const character_id target;
        std::uint32_t value;
        const healing_kind kind = healing_kind::normal;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(healing);
    };

    struct healed
    {
        static constexpr event_category category = event_category::normal;
        const effect_source_id source;
        const character_id target;
        const std::uint32_t value;
        const healing_kind kind = healing_kind::normal;
        const std::uint32_t expected_value = value;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(healed);
    };

    // Element application events.
    using element_application_source_id =
        variant_entity_id<entity_category::hand_card, entity_category::deck_card, entity_category::hand_card_status, entity_category::deck_card_status, entity_category::support, entity_category::summon, entity_category::combat_status, entity_category::character, entity_category::skill, entity_category::attachment>;

    inline player_id source_player(const element_application_source_id& source) noexcept
    {
        return source.player_id();
    }

    struct elemental_reaction_will_occur
    {
        static constexpr event_category category = event_category::immediate;
        const element_application_source_id source;
        const character_id target;
        const element incoming_element;
        const element_aura reacted_aura;
        const reaction_id reaction;
        const element_application_cause cause = element_application_cause::effect;
        element_aura new_aura = element_aura::none;
        bool cancel_default_effects = false;
        const damage_flags flags{};
        player_id source_player() const noexcept { return givm::source_player(source); }
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(elemental_reaction_will_occur);
    };

    struct after_elemental_reaction
    {
        static constexpr event_category category = event_category::normal;
        const element_application_source_id source;
        const character_id target;
        const element incoming_element;
        const element_aura reacted_aura;
        const reaction_id reaction;
        const element_application_cause cause = element_application_cause::effect;
        const damage_flags flags{};
        player_id source_player() const noexcept { return givm::source_player(source); }
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(after_elemental_reaction);
    };

    // Defeat events.
    struct character_will_be_defeated
    {
        static constexpr event_category category = event_category::immediate;
        const character_id target;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(character_will_be_defeated);
    };

    struct this_character_defeated
    {
        static constexpr event_category category = event_category::normal;
        const after_damage damage;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(this_character_defeated);
    };

    struct character_revived
    {
        static constexpr event_category category = event_category::normal;
        const character_id target;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(character_revived);
    };

    // Entity events.
    struct this_support_enter
    {
        static constexpr event_category category = event_category::immediate;
    };

    struct support_added
    {
        static constexpr event_category category = event_category::normal;
        const support_id support;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(support_added);
    };

    struct this_support_state_change
    {
        static constexpr event_category category = event_category::normal;
        const support_state previous;
        const support_state current;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(this_support_state_change);
    };

    struct support_state_changed
    {
        static constexpr event_category category = event_category::normal;
        const support_id support;
        const support_state previous;
        const support_state current;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(support_state_changed);
    };

    struct this_support_remove
    {
        static constexpr event_category category = event_category::normal;
    };

    struct support_removed
    {
        static constexpr event_category category = event_category::normal;
        const support_id support;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(support_removed);
    };

    struct this_summon_enter
    {
        static constexpr event_category category = event_category::normal;
    };

    struct this_summon_resummon
    {
        static constexpr event_category category = event_category::normal;
        const summon_state state;
        bool refreshed = false;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(this_summon_resummon);
    };

    struct summoned
    {
        static constexpr event_category category = event_category::normal;
        const summon_id summon;
        const bool refreshed = false;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(summoned);
    };

    struct this_summon_remove
    {
        static constexpr event_category category = event_category::normal;
    };

    struct summon_removed
    {
        static constexpr event_category category = event_category::normal;
        const summon_id summon;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(summon_removed);
    };

    struct this_combat_status_regenerate
    {
        static constexpr event_category category = event_category::normal;
        const combat_status_state state;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(this_combat_status_regenerate);
    };

    struct this_combat_status_state_change
    {
        static constexpr event_category category = event_category::normal;
        const combat_status_state previous;
        const combat_status_state current;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(this_combat_status_state_change);
    };

    struct this_combat_status_remove
    {
        static constexpr event_category category = event_category::normal;
    };

    struct combat_status_removed
    {
        static constexpr event_category category = event_category::normal;
        const combat_status_id status;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(combat_status_removed);
    };

    struct this_attachment_reapply
    {
        static constexpr event_category category = event_category::normal;
        const attachment_state state;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(this_attachment_reapply);
    };

    struct this_attachment_state_change
    {
        static constexpr event_category category = event_category::normal;
        const attachment_state previous;
        const attachment_state current;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(this_attachment_state_change);
    };

    struct this_attachment_remove
    {
        static constexpr event_category category = event_category::normal;
    };

    struct attachment_added
    {
        static constexpr event_category category = event_category::normal;
        const attachment_id attachment;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(attachment_added);
    };

    struct attachment_removed
    {
        static constexpr event_category category = event_category::normal;
        const attachment_id attachment;
        GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND(attachment_removed);
    };

#undef GIVM_CLANG22_TRIVIALLY_COPYABLE_WORKAROUND

}

#endif
