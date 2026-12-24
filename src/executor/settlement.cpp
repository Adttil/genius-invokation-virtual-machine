#include <givm/executor.hpp>
#include "settlement.hpp"

namespace givm::detail
{
    const record_execute_fn ensure_active_work = settlement_driver::ensure_active_characters_alive;
    const record_execute_fn end_game_work = settlement_driver::end_game;

    // Generate dispatch addresses once. Custom code can issue any supported notification
    // without including the executor implementation or repeating its subscriber list.
    template<class TEvent>
    consteval notification_routes make_routes()
    {
        notification_routes routes{};
        if constexpr(broadcast_event<TEvent>)
        {
            routes.broadcast = settlement_driver::process_event<TEvent>;
            routes.custom_broadcast = settlement_driver::process_event<TEvent, true>;
            routes.collect = settlement_driver::process_event<TEvent, false, true>;
            routes.custom_collect = settlement_driver::process_event<TEvent, true, true>;
            routes.dispatch = settlement_driver::dispatch<TEvent>;
            routes.history = settlement_driver::record_history<TEvent>;
        }
        entity_ids::each([&]<class TId>
        {
            if constexpr(recipient_for<TId, TEvent>)
            {
                routes.single[static_cast<std::size_t>(TId::category)] =
                    settlement_driver::process_single_event<TEvent, TId>;
            }
        });
        return routes;
    }

    constinit const std::array<notification_routes, queued_events::size()> event_routes =
        []<class... T>(type_list<T...>) { return std::array{ make_routes<T>()... }; }(queued_events{});

    using kind = settlement_record_kind;

    template<class TEvent>
    void collect_departure(responder_collector<TEvent>& collector)
    {
        const auto& [self] = collector.event();
        collector.add(self, response_filter::unconditional);
        collector.add_default();
    }

    template<class TEvent>
    bool notify_departure(settlement_writer& output, settlement_record record)
    {
        if(not record.holds<TEvent>()) return false;
        output.broadcast(record.get<TEvent>(), collect_departure<TEvent>);
        return true;
    }

    void notify_ordinary(settlement_writer& output, settlement_record record)
    {
        if(record.kind() == kind::broadcast && (notify_departure<attachment_removed>(output, record)
            || notify_departure<combat_status_removed>(output, record) || notify_departure<summon_removed>(output, record)
            || notify_departure<support_removed>(output, record) || notify_departure<hand_card_discarded>(output, record)
            || notify_departure<deck_card_discarded>(output, record))) return;
        output.forward(record);
    }

    void collect_lethal_damage(responder_collector<after_damage>& collector)
    {
        const auto target = collector.table()[collector.event().target];
        if(not target.state().alive)
        {
            for(auto skill : target.skills()) collector.add(skill, response_filter::valid);
            for(auto attachment : target.attachments()) collector.add(attachment, response_filter::valid);
        }
        collector.add_default();
    }

    bool notify_damage(settlement_writer& output, const after_damage& event)
    {
        output.broadcast(event, event.defeated ? collect_lethal_damage : nullptr);
        return event.defeated;
    }

    template<class Range>
    void forward_ordinary(Range segment, settlement_writer& output)
    {
        for(auto record : segment)
            if(record.kind() != kind::hand_entry && record.kind() != kind::damage)
                notify_ordinary(output, record);
        for(auto record : segment)
        {
            if(record.kind() != kind::hand_entry) continue;
            if(record.in_hand_at_segment_end() || (record.template holds<card_drawn>()
                ? record.template get<card_drawn>().overflow : record.template get<hand_card_added>().overflow))
                output.forward(record);
        }
    }

    // The same slot array serves all segments. Each target's hits occupy a contiguous
    // slice of the offset array, without moving the raw hits or linking them together.
    struct damage_groups
    {
        struct slot
        {
            optional_index summary;
            std::size_t next;
            std::size_t ordered_target;
            bool in_segment = false;
            bool defeated = false;
        };

        std::span<slot> slots;
        bool has_defeat = false;

        template<class Range>
        void summarize(Range records, settlement_writer& output)
        {
            auto& storage = output.records_;
            std::size_t count = 0;
            for(auto record : records)
            {
                if(record.kind() != kind::damage) continue;
                const auto hit = record.template get<damage_hit>();
                auto& group = slots[damage_index(hit.target)];
                if(not group.summary)
                {
                    damage_total total{ record.item_.offset };
                    total.add(hit);
                    group.summary = store_record(storage, total);
                }
                else
                {
                    auto& total = record_at<damage_total>(storage, *group.summary);
                    total.add(hit);
                    // A single hit is addressed directly by total.first.
                    count += total.count == 1 ? 2 : 1;
                    ++total.count;
                }
            }
            if(count == 0) return;

            const auto begin = records_end(storage);
            auto offsets = get<0>(get<0>(storage.top<substack_t>()).push(dynamic_array<std::size_t>(count)));
            std::size_t cursor = 0;
            for(auto record : records)
            {
                if(record.kind() != kind::damage) continue;
                auto& group = slots[damage_index(record.template get<damage_hit>().target)];
                auto& total = record_at<damage_total>(storage, *group.summary);
                if(total.count == 1) continue;
                if(total.first == record.item_.offset)
                {
                    total.offsets = begin + cursor * sizeof(std::size_t);
                    group.next = cursor;
                    cursor += total.count;
                }
                offsets[group.next++] = record.item_.offset;
            }
        }

        template<class Range>
        void dispatch(Range segment, settlement_writer& output, damage_summary_scope scope)
        {
            std::size_t count = 0;
            for(auto record : segment)
            {
                if(record.kind() != kind::damage) continue;
                const auto hit = record.template get<damage_hit>();
                const auto index = damage_index(hit.target);
                auto& group = slots[index];
                if(not group.in_segment)
                {
                    slots[count++].ordered_target = index;
                    group.in_segment = true;
                    group.defeated = false;
                }
                group.defeated |= hit.defeated;
            }
            for(bool defeated : { false, true })
                for(const auto& entry : slots.first(count))
                {
                    auto& group = slots[entry.ordered_target];
                    if(group.defeated != defeated) continue;
                    has_defeat |= notify_damage(output, damage_notice{ *group.summary, defeated }.event(output.records_));
                    if(scope == damage_summary_scope::segment) group.summary = {};
                    group.in_segment = false;
                }
        }

        static void arrange(settlement_view input, settlement_writer& output)
        {
            const auto records = input.records();
            if(input.slots_ == 0)
            {
                for(auto segment : records | std::views::chunk_by(same_segment))
                    forward_ordinary(segment, output);
                return;
            }

            auto& scratch = output.scratch_;
            auto slots = get<0>(scratch.push(dynamic_array<slot>(input.slots_)));
            std::ranges::fill(slots, slot{});
            damage_groups groups{ slots };
            if(input.scope_ == damage_summary_scope::settlement) groups.summarize(records, output);
            for(auto segment : records | std::views::chunk_by(same_segment))
            {
                forward_ordinary(segment, output);
                if(input.scope_ == damage_summary_scope::segment) groups.summarize(segment, output);
                groups.dispatch(segment, output, input.scope_);
            }
            scratch.pop<slot[]>();
            if(groups.has_defeat) output.ensure_active_characters_alive();
        }

        static bool same_segment(settlement_record left, settlement_record right) noexcept
        {
            return left.segment() == right.segment();
        }
    };
}

namespace givm
{
    void official_settlement(settlement_view input, settlement_writer& output)
    {
        detail::damage_groups::arrange(input, output);
    }

    void unmerged_settlement(settlement_view input, settlement_writer& output)
    {
        bool has_defeat = false;
        for(auto segment : input.records() | std::views::chunk_by(detail::damage_groups::same_segment))
        {
            detail::forward_ordinary(segment, output);
            for(auto record : segment)
                if(record.kind() == settlement_record_kind::damage)
                    has_defeat |= detail::notify_damage(output, output.make_after_damage(record));
        }
        if(has_defeat) output.ensure_active_characters_alive();
    }

    void chronological_settlement(settlement_view input, settlement_writer& output)
    {
        bool has_defeat = false;
        for(auto record : input.records())
        {
            if(record.kind() == settlement_record_kind::damage)
                has_defeat |= detail::notify_damage(output, output.make_after_damage(record));
            else detail::notify_ordinary(output, record);
        }
        if(has_defeat) output.ensure_active_characters_alive();
    }
}
