#ifndef GIVM_EXECUTOR_SETTLEMENT_HPP
#define GIVM_EXECUTOR_SETTLEMENT_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <ranges>
#include <stdexcept>

#include "../definition_common.hpp"
#include "../utils/stack.hpp"
#include "compile_options.hpp"
#include "execution_state.hpp"
#include "responder_collector.hpp"

namespace givm
{
    enum class settlement_record_kind : std::uint8_t
    {
        broadcast, single, removal, deferred_effect, selection, hand_entry, damage, finish_skill, finish_round
    };
}

namespace givm::detail
{
    struct settlement_driver;
    struct damage_groups;
    using record_execute_fn = std::optional<execution_state> (*)(
        const definition_library&, unrestricted_table&, execution_context&, random_fn&);

    extern const record_execute_fn cleanup_defeated;

    struct alignas(max_alignment) queued_work
    {
        record_execute_fn execute;
        std::size_t offset;
    };

    template<class T> inline constexpr char record_type{};

    struct record_descriptor
    {
        record_execute_fn execute;
        const char* type;
        settlement_record_kind kind;
        entity_category recipient = entity_category::null;
        std::size_t recipient_offset = 0;
    };

    struct alignas(max_alignment) raw_record
    {
        const record_descriptor* descriptor;
        std::size_t offset;
        std::size_t segment;
        bool in_hand_at_segment_end = false;
        bool pending_dying = false;
    };

    template<class T>
    const T& record_at(const frame_stack& storage, std::size_t offset) noexcept
    {
        return *std::launder(reinterpret_cast<const T*>(storage.data() + offset));
    }

    template<class T>
    T& record_at(frame_stack& storage, std::size_t offset) noexcept
    {
        return *std::launder(reinterpret_cast<T*>(storage.data() + offset));
    }

    inline std::size_t records_end(const frame_stack& storage) noexcept
    {
        return storage.size() - substack_tail_size;
    }

    template<class T>
    std::size_t store_record(frame_stack& storage, const T& value)
    {
        // A fixed member sits at the end of its frame, after any alignment padding.
        get<0>(storage.top<substack_t>()).push(value);
        return records_end(storage) - sizeof(T);
    }

    template<class TEvent, class TId>
    struct directed_event
    {
        TEvent event;
        TId entity;
    };

    // Generated from the event subscriptions in the executor translation unit.
    struct notification_routes
    {
        record_execute_fn broadcast;
        record_execute_fn custom_broadcast;
        record_execute_fn collect;
        record_execute_fn custom_collect;
        record_execute_fn dispatch;
        record_execute_fn history;
        record_execute_fn removed;
        std::array<record_execute_fn, static_cast<std::size_t>(entity_category::null)> single;
    };

    // Generate a unique index for all normal events handled by at least one entity.
    template<class... T>
    struct event_set : type_list<T...>
    {
        template<class E>
        using with = std::conditional_t<E::category == event_category::normal
            && !std::same_as<E, this_character_defeated>
            && !(std::same_as<E, T> || ...), event_set<T..., E>, event_set>;
    };

    template<class Set, class... T>
    struct add_events;

    template<class Set>
    struct add_events<Set> { using type = Set; };

    template<class Set, class E, class... T>
    struct add_events<Set, E, T...> : add_events<typename Set::template with<E>, T...> {};

    template<class... T>
    using unique_normal_events = typename add_events<event_set<>, T...>::type;

    using queued_events = decltype([]<std::size_t... I>(std::index_sequence<I...>)
    {
        using events = type_list_cat<typename subscribed_events<static_cast<entity_category>(I)>::template apply<type_list>...>;
        return typename events::template apply<unique_normal_events>{};
    }(std::make_index_sequence<static_cast<std::size_t>(entity_category::null)>{}));

    extern const std::array<notification_routes, queued_events::size()> event_routes;

    template<class T>
    concept queued_event = requires { queued_events::template index_of<T>(); };

    template<class TEvent>
    concept broadcast_event = queued_event<TEvent> && !std::same_as<TEvent, this_routine_call>;

    template<class TEvent>
    concept removal_event = std::same_as<TEvent, this_attachment_remove> || std::same_as<TEvent, this_combat_status_remove>
        || std::same_as<TEvent, this_summon_remove> || std::same_as<TEvent, this_support_remove>
        || std::same_as<TEvent, this_hand_card_discard> || std::same_as<TEvent, this_deck_card_discard>;

    template<class TId, class TEvent>
    concept recipient_for = std::same_as<TId, entity_id<TId::category>>
        && requires { subscribed_events<TId::category>::template index_of<TEvent>(); };

    // Only relative locations survive suspension. Borrow the current storage for each handler.
    struct damage_notice
    {
        std::size_t total;
        bool defeated;

        after_damage event(const frame_stack& records) const noexcept
        {
            const auto& data = record_at<damage_total>(records, total);
            const auto& first = record_at<damage_hit>(records, data.first);
            return { first.source, first.target, data.value, data.type, data.flags, data.reaction, defeated,
                first.flags, damage_hits_view{ records, total } };
        }
    };

    template<class TEvent>
    using response_payload = std::conditional_t<std::same_as<TEvent, after_damage>
        || std::same_as<TEvent, this_character_defeated>, damage_notice, TEvent>;

    template<class TEvent>
    struct custom_notification
    {
        response_payload<TEvent> payload;
        collect_fn<TEvent> collect;
    };

    inline void schedule(frame_stack& queue, record_execute_fn execute, std::size_t offset)
    {
        get<0>(queue.top<substack_t>()).push(queued_work{ execute, offset });
    }
}

namespace givm
{
    class settlement_record
    {
        friend class settlement_view;
        friend class settlement_writer;
        friend struct detail::settlement_driver;
        friend struct detail::damage_groups;

        const frame_stack* records_;
        detail::raw_record item_;

        settlement_record(const frame_stack& records, detail::raw_record item) noexcept
        : records_{ &records }, item_{ item }
        {}

    public:
        std::size_t segment() const noexcept { return item_.segment; }
        settlement_record_kind kind() const noexcept { return item_.descriptor->kind; }
        bool in_hand_at_segment_end() const noexcept { return item_.in_hand_at_segment_end; }

        template<class T>
        bool holds() const noexcept { return item_.descriptor->type == &detail::record_type<T>; }

        template<class T>
        T get() const
        {
#ifndef NDEBUG
            if(not holds<T>()) throw std::invalid_argument{ "settlement record type mismatch" };
#endif
            return detail::record_at<T>(*records_, item_.offset);
        }

        template<class TId> requires std::same_as<TId, entity_id<TId::category>>
        TId recipient() const
        {
#ifndef NDEBUG
            if(item_.descriptor->recipient != TId::category) throw std::invalid_argument{ "settlement recipient type mismatch" };
#endif
            return detail::record_at<TId>(*records_, item_.offset + item_.descriptor->recipient_offset);
        }
    };

    class settlement_view
    {
        friend struct detail::settlement_driver;
        friend struct detail::damage_groups;

        const definition_library* library_;
        const givm::table* table_;
        const frame_stack* records_;
        const frame_stack* queue_;
        std::size_t begin_;
        std::size_t size_;
        std::size_t segments_;
        std::size_t slots_;
        damage_summary_scope scope_;

        settlement_view(const definition_library& library, const givm::table& table, const frame_stack& records,
            const frame_stack& queue, std::size_t begin, std::size_t size, std::size_t segments, std::size_t slots,
            damage_summary_scope scope) noexcept
        : library_{ &library }, table_{ &table }, records_{ &records }, queue_{ &queue }, begin_{ begin },
          size_{ size }, segments_{ segments }, slots_{ slots }, scope_{ scope }
        {}

    public:
        const definition_library& library() const noexcept { return *library_; }
        const givm::table& table() const noexcept { return *table_; }
        damage_summary_scope damage_scope() const noexcept { return scope_; }
        std::size_t segment_count() const noexcept { return segments_; }

        auto records() const noexcept
        {
            return std::views::iota(std::size_t{}, size_) | std::views::transform(
                [records = records_, queue = queue_, begin = begin_](std::size_t i)
                {
                    return settlement_record{ *records, detail::record_at<detail::raw_record>(*queue,
                        begin + i * sizeof(detail::raw_record)) };
                });
        }
    };

    template<detail::broadcast_event TEvent>
    class pending_broadcast
    {
        friend class settlement_writer;

        frame_stack& queue_;
        std::size_t offset_;

        pending_broadcast(frame_stack& queue, std::size_t offset) noexcept
        : queue_{ queue }, offset_{ offset }
        {}

    public:
        pending_broadcast(const pending_broadcast&) = delete;
        pending_broadcast& operator=(const pending_broadcast&) = delete;

        void record_history() const
        {
            detail::schedule(queue_, detail::event_routes[detail::queued_events::index_of<TEvent>()].history, offset_);
        }
    };

    class settlement_writer
    {
        friend struct detail::settlement_driver;
        friend struct detail::damage_groups;

        frame_stack& records_;
        frame_stack& queue_;
        frame_stack& scratch_;
        bool check_active_ = false;

        settlement_writer(frame_stack& records, frame_stack& queue, frame_stack& scratch) noexcept
        : records_{ records }, queue_{ queue }, scratch_{ scratch }
        {}

        template<class TEvent>
        detail::response_payload<TEvent> payload(const TEvent& event) const
        {
            if constexpr(std::same_as<TEvent, after_damage>)
            {
#ifndef NDEBUG
                if(event.hits.records_ != &records_)
                    throw std::invalid_argument{ "after_damage requires hits in this settlement" };
#endif
                return { event.hits.total_, event.defeated };
            }
            else return event;
        }

        template<class TEvent>
        std::size_t schedule_notification(const TEvent& event, collect_fn<TEvent> collect,
            detail::record_execute_fn standard, detail::record_execute_fn custom)
        {
            if(collect)
            {
                const auto offset = detail::store_record(records_, detail::custom_notification<TEvent>{ payload(event), collect });
                detail::schedule(queue_, custom, offset);
                return offset;
            }
            const auto offset = detail::store_record(records_, payload(event));
            detail::schedule(queue_, standard, offset);
            return offset;
        }

        void validate_hit(settlement_record record, character_id target) const
        {
#ifndef NDEBUG
            if(record.records_ != &records_ || record.get<damage_hit>().target != target)
                throw std::invalid_argument{ "damage summary requires hits on the same target in this settlement" };
#endif
        }

        template<bool IncludeDefeat>
        after_damage merge_damage(settlement_record record)
        {
            const auto hit = record.get<damage_hit>();
            validate_hit(record, hit.target);
            detail::damage_total total{ record.item_.offset };
            total.add(hit);
            return detail::damage_notice{ detail::store_record(records_, total), IncludeDefeat && hit.defeated }.event(records_);
        }

        template<bool IncludeDefeat, std::ranges::forward_range Range>
        after_damage merge_damage(Range&& hits)
        {
            const auto count = static_cast<std::size_t>(std::ranges::distance(hits));
#ifndef NDEBUG
            if(count == 0) throw std::invalid_argument{ "empty damage summary" };
#endif
            const auto first = *std::ranges::begin(hits);
            if(count == 1) return merge_damage<IncludeDefeat>(first);
            const auto target = first.template get<damage_hit>().target;
            const auto offsets = detail::records_end(records_);
            const auto indices = get<0>(get<0>(records_.top<substack_t>()).push(dynamic_array<std::size_t>(count)));
            detail::damage_total total{ first.item_.offset, count, offsets };
            bool defeated = false;
            std::size_t i = 0;
            for(const auto record : hits)
            {
                validate_hit(record, target);
                indices[i++] = record.item_.offset;
                const auto hit = record.template get<damage_hit>();
                total.add(hit);
                if constexpr(IncludeDefeat) defeated |= hit.defeated;
            }
            return detail::damage_notice{ detail::store_record(records_, total), defeated }.event(records_);
        }

    public:
        settlement_writer(const settlement_writer&) = delete;
        settlement_writer& operator=(const settlement_writer&) = delete;

        void forward(settlement_record record)
        {
#ifndef NDEBUG
            if(record.records_ != &records_ || record.kind() == settlement_record_kind::damage)
                throw std::invalid_argument{ "forward requires a non-damage record in this settlement" };
#endif
            detail::schedule(queue_, record.item_.descriptor->execute, record.item_.offset);
        }

        template<detail::broadcast_event TEvent>
        void broadcast(const TEvent& event, std::type_identity_t<collect_fn<TEvent>> collect = nullptr)
        {
            const auto& routes = detail::event_routes[detail::queued_events::index_of<TEvent>()];
            schedule_notification(event, collect, routes.broadcast, routes.custom_broadcast);
        }

        template<detail::broadcast_event TEvent, class Between>
        requires std::invocable<Between, pending_broadcast<TEvent>&>
        void dispatch(const TEvent& event, Between&& between, std::type_identity_t<collect_fn<TEvent>> collect = nullptr)
        {
            const auto& routes = detail::event_routes[detail::queued_events::index_of<TEvent>()];
            const auto offset = schedule_notification(event, collect, routes.collect, routes.custom_collect);
            pending_broadcast<TEvent> pending{ queue_, offset };
            std::forward<Between>(between)(pending);
            detail::schedule(queue_, routes.dispatch, offset);
        }

        template<detail::broadcast_event TEvent>
        void record_history(const TEvent& event)
        {
            detail::schedule(queue_, detail::event_routes[detail::queued_events::index_of<TEvent>()].history,
                detail::store_record(records_, payload(event)));
        }

        template<class TId, detail::queued_event TEvent> requires detail::recipient_for<TId, TEvent>
        void send(TId id, const TEvent& event)
        {
            const auto& routes = detail::event_routes[detail::queued_events::index_of<TEvent>()];
            using record = detail::directed_event<detail::response_payload<TEvent>, TId>;
            detail::schedule(queue_, routes.single[static_cast<std::size_t>(TId::category)],
                detail::store_record(records_, record{ payload(event), id }));
        }

        template<class TId, detail::removal_event TEvent> requires detail::recipient_for<TId, TEvent>
        void send_removed(TId id, const TEvent& event)
        {
            const auto& routes = detail::event_routes[detail::queued_events::index_of<TEvent>()];
            detail::schedule(queue_, routes.removed, detail::store_record(records_, detail::directed_event<TEvent, TId>{ event, id }));
        }

        after_damage make_after_damage(settlement_record hit) { return merge_damage<true>(hit); }
        after_damage make_after_damage_without_defeat(settlement_record hit) { return merge_damage<false>(hit); }

        template<std::ranges::forward_range Range>
        requires std::same_as<std::ranges::range_value_t<Range>, settlement_record>
        after_damage make_after_damage(Range&& hits) { return merge_damage<true>(hits); }

        template<std::ranges::forward_range Range>
        requires std::same_as<std::ranges::range_value_t<Range>, settlement_record>
        after_damage make_after_damage_without_defeat(Range&& hits) { return merge_damage<false>(hits); }

        void clear_defeated_attachments(const after_damage& event)
        {
            detail::schedule(queue_, detail::cleanup_defeated, payload(event).total);
        }

        void check_active_characters() noexcept { check_active_ = true; }
    };
}

#endif
