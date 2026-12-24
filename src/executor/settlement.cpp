#include <givm/executor.hpp>
#include "settlement.hpp"

namespace givm::detail
{
    const record_execute_fn damage_dispatch::normal = settlement_driver::process_damage<true, false, false>;
    const record_execute_fn damage_dispatch::defeated = settlement_driver::process_damage<true, false, true>;
    const record_execute_fn damage_dispatch::cleanup = settlement_driver::process_damage<false, true, true>;
    const record_execute_fn damage_dispatch::combined = settlement_driver::process_damage<true, true, true>;

    // Generate dispatch addresses once. Custom code can issue any supported notification
    // without including the executor implementation or repeating its subscriber list.
    template<class TEvent>
    consteval notification_routes make_routes()
    {
        notification_routes routes{};
        if constexpr(not std::same_as<TEvent, this_routine_call>)
            routes.broadcast = settlement_driver::process_event<TEvent>;
        entity_ids::each([&]<class TId>
        {
            if constexpr(requires { subscribed_events<TId::category>::template index_of<TEvent>(); })
                routes.single[static_cast<std::size_t>(TId::category)] =
                    settlement_driver::process_single_event<TEvent, TId>;
        });
        return routes;
    }

    constinit const std::array<notification_routes, queued_events::size()> event_routes =
        []<class... T>(type_list<T...>) { return std::array{ make_routes<T>()... }; }(queued_events{});

    using kind = settlement_record_kind;

    void notify_damage(settlement_writer& output, damage_summary summary, bool defeated)
    {
        if(defeated)
        {
            output.broadcast_with_defeat_cleanup(summary);
            output.check_active_characters();
        }
        else output.broadcast(summary);
    }

    void notify_hit(settlement_writer& output, settlement_record record)
    {
        notify_damage(output, output.summarize_damage(record), record.get<damage_hit>().defeated);
    }

    template<class Range>
    void forward_ordinary(Range segment, settlement_writer& output)
    {
        for(auto record : segment)
            if(record.kind() != kind::hand_entry && record.kind() != kind::damage)
                output.forward(record);
        for(auto record : segment)
            if(record.kind() == kind::hand_entry && record.retained()) output.forward(record);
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
                    notify_damage(output, damage_summary{ *group.summary }, defeated);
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
        for(auto segment : input.records() | std::views::chunk_by(detail::damage_groups::same_segment))
        {
            detail::forward_ordinary(segment, output);
            for(auto record : segment)
                if(record.kind() == settlement_record_kind::damage)
                    detail::notify_hit(output, record);
        }
    }

    void chronological_settlement(settlement_view input, settlement_writer& output)
    {
        for(auto record : input.records())
        {
            if(record.kind() == settlement_record_kind::damage) detail::notify_hit(output, record);
            else if(record.retained()) output.forward(record);
        }
    }
}
