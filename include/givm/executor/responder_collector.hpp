#ifndef GIVM_EXECUTOR_RESPONDER_COLLECTOR_HPP
#define GIVM_EXECUTOR_RESPONDER_COLLECTOR_HPP

#include <cstdint>
#include <type_traits>
#include <utility>
#include <vector>

#include "library.hpp"

namespace givm
{
    enum class response_filter : std::uint8_t { active, valid, unconditional };
}

namespace givm::detail
{
    struct settlement_driver;

    template<class TEvent>
    struct handler_types
    {
        template<class... TId>
        using subscribed = type_list_cat<std::conditional_t<
            requires { subscribed_events<TId::category>::template index_of<TEvent>(); },
            type_list<TId>, type_list<>>...>;

        template<class... TId>
        using variant = variant_entity_id<TId::category...>;

        using type = entity_ids::apply<subscribed>::template apply<variant>;
    };

    template<class TEvent>
    using handler_id = typename handler_types<TEvent>::type;

    // A response keeps the definition that subscribed, even if a nested effect replaces it.
    template<class TId>
    struct response_target
    {
        TId entity;
        // The entity already identifies the category, so those bits can hold the filter.
        std::uint64_t definition_and_filter;

        response_target(TId id, std::uint64_t index, response_filter filter) noexcept
        : entity{ id }, definition_and_filter{ index | (std::uint64_t(filter) << definition_id_bit_width) }
        {}

        std::uint64_t definition_index() const noexcept { return definition_and_filter & definition_index_mask; }
        response_filter filter() const noexcept { return static_cast<response_filter>(definition_and_filter >> definition_id_bit_width); }
    };

    template<class TEvent>
    using broadcast_target = std::conditional_t<TEvent::category == event_category::preview,
        handler_id<TEvent>, response_target<handler_id<TEvent>>>;

    template<class TEvent, class TEntity>
    void append_broadcast_target(
        const definition_library& library, TEntity entity, std::vector<broadcast_target<TEvent>>& targets,
        response_filter filter = response_filter::active
    )
    {
        if constexpr(requires { subscribed_events<TEntity::category>::template index_of<TEvent>(); })
        {
            if(filter != response_filter::unconditional && not entity) return;
            const auto definition = entity.definition_id();
            if(not library[definition].template can_handle<TEvent, TEntity::category>()) return;
            if constexpr(TEvent::category == event_category::preview)
                targets.push_back(entity.id());
            else
                targets.emplace_back(entity.id(), definition.value(), filter);
        }
    }

    template<class TEvent>
    void append_player_targets(const definition_library& library, const table& table, player_id id,
        std::vector<broadcast_target<TEvent>>& targets)
    {
        const auto append_character = [&](auto character)
        {
            if(not character || not character.state().alive) return;
            for(auto skill : character.skills())
                append_broadcast_target<TEvent>(library, skill, targets);
            for(auto attachment : character.attachments())
                append_broadcast_target<TEvent>(library, attachment, targets);
        };

        const auto player = table[id];
        const auto characters = player.template characters<false>();
        const auto active_character = player.state().active_character;
        if(active_character) append_character(table[*active_character]);
        for(auto combat_status : player.combat_statuses())
        {
            append_broadcast_target<TEvent>(library, combat_status, targets);
        }
        if(active_character)
        {
            auto index = table[*active_character].state().position;
            for(std::size_t offset = 1; offset < characters.size(); ++offset)
            {
                if(++index == characters.size()) index = 0;
                append_character(characters[index]);
            }
        }
        else
        {
            for(auto character : characters) append_character(character);
        }
        for(auto summon : player.summons())
        {
            append_broadcast_target<TEvent>(library, summon, targets);
        }
        for(auto support : player.supports())
        {
            append_broadcast_target<TEvent>(library, support, targets);
        }
        for(auto card : player.hand_cards())
        {
            append_broadcast_target<TEvent>(library, card, targets);
            for(auto status : card.statuses())
            {
                append_broadcast_target<TEvent>(library, status, targets);
            }
        }
        for(auto card : player.deck_cards())
        {
            append_broadcast_target<TEvent>(library, card, targets);
            for(auto status : card.statuses())
            {
                append_broadcast_target<TEvent>(library, status, targets);
            }
        }
    }

    template<class TEvent>
    void append_default_targets(const definition_library& library, const table& table,
        std::vector<broadcast_target<TEvent>>& targets)
    {
        const auto active = table.state().active_player;
        append_player_targets<TEvent>(library, table, active, targets);
        append_player_targets<TEvent>(library, table, other_player(active), targets);
    }

    template<class TEvent>
    std::vector<broadcast_target<TEvent>> collect_all_broadcast_targets(
        const definition_library& library, const table& table)
    {
        std::vector<broadcast_target<TEvent>> targets;
        append_default_targets<TEvent>(library, table, targets);
        return targets;
    }
}

namespace givm
{
    template<class TEvent>
    class responder_collector
    {
        friend struct detail::settlement_driver;
        const definition_library& library_;
        const givm::table& table_;
        const TEvent& event_;
        std::vector<detail::broadcast_target<TEvent>>& targets_;

        responder_collector(const definition_library& library, const givm::table& table, const TEvent& event,
            std::vector<detail::broadcast_target<TEvent>>& targets) noexcept
        : library_{ library }, table_{ table }, event_{ event }, targets_{ targets }
        {}

    public:
        responder_collector(const responder_collector&) = delete;
        responder_collector& operator=(const responder_collector&) = delete;

        const definition_library& library() const noexcept { return library_; }
        const givm::table& table() const noexcept { return table_; }
        const TEvent& event() const noexcept { return event_; }

        template<class T>
        requires requires { detail::entity_views::index_of<T>(); subscribed_events<T::category>::template index_of<TEvent>(); }
        void add(T entity, response_filter filter = response_filter::active)
        {
            if constexpr(requires { entity.character(); })
                if(filter == response_filter::active && not entity.character().state().alive) return;
            detail::append_broadcast_target<TEvent>(library_, entity, targets_, filter);
        }

        template<class TId>
        requires requires { detail::entity_ids::index_of<TId>(); subscribed_events<TId::category>::template index_of<TEvent>(); }
        void add(TId id, response_filter filter = response_filter::active)
        {
            add(table_[id], filter);
        }

        void add_default(player_id player)
        {
            detail::append_player_targets<TEvent>(library_, table_, player, targets_);
        }

        void add_default()
        {
            detail::append_default_targets<TEvent>(library_, table_, targets_);
        }
    };

    template<class TEvent>
    using collect_fn = void (*)(responder_collector<TEvent>&);
}

#endif
