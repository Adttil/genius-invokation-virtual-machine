#ifndef GIVM_PRIVATE_EXECUTOR_SETTLEMENT_HPP
#define GIVM_PRIVATE_EXECUTOR_SETTLEMENT_HPP

#include "response.hpp"

#include <utility>

#include <givm/macro_define.hpp>

namespace givm::detail
{
    inline execution_state complete_queued_response(const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn& random)
    {
        const auto completion = get<0>(context.stack().top<queued_response_completion, response_return>()).complete;
        return completion(library, table, context, random);
    }

    inline execution_state resume_notification(const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn& random)
    {
        const auto continuation = get<0>(context.stack().top<notification_continuation>());
        context.stack().pop<notification_continuation>();
        context.jump(continuation.resume);
        return continuation.next(library, table, context, random);
    }

    template<class TEvent>
    struct queued_broadcast
    {
        static execution_state resume(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn& random)
        {
            if(not continue_broadcast<TEvent, true>(library, table, context, random, complete))
                return continue_execution;
            pop_broadcast<TEvent>(context);
            if constexpr(TEvent::category == event_category::immediate)
                return resume_notification(library, table, context, random);
            else return context.jump(get<0>(context.stack().top<notification_continuation>()).resume);
        }

        static execution_state complete(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn& random)
        {
            const auto result = get<1>(context.stack().top<queued_response_completion, response_return>()).result;
            context.stack().pop<queued_response_completion, response_return>();
            const auto frame = context.stack().top<broadcast_target<TEvent>[], broadcast_progress, response_payload<TEvent>, response_return>();
            auto& progress = get<1>(frame);
            if(result == return_response::null) { ++progress.cursor; progress.response_index = 0; }
            else progress.response_index = result;
            return resume(library, table, context, random);
        }

        static execution_state start(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn& random, const TEvent& event,
            std::span<const broadcast_target<TEvent>> targets, execute_fn next, execution_position response_position)
        {
            library.record_history(event, table);
            context.stack().push(notification_continuation{ next, context.position() });
            prepare_broadcast<TEvent>(targets, event, table, context.stack(), response_position - sizeof(execute_fn));
            return resume(library, table, context, random);
        }
    };

    template<class TEvent, class TId, bool AllowRemoved = true>
    struct queued_single_response
    {
        static execution_state resume(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn& random)
        {
            if(not continue_single_response<TEvent, TId, true>(library, table, context, random, complete))
                return continue_execution;
            pop_single_response<TEvent, TId>(context);
            return context.jump(get<0>(context.stack().top<notification_continuation>()).resume);
        }

        static execution_state complete(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn& random)
        {
            const auto result = get<1>(context.stack().top<queued_response_completion, response_return>()).result;
            context.stack().pop<queued_response_completion, response_return>();
            get<0>(context.stack().top<single_response_progress<TId>, response_payload<TEvent>, response_return>()).response_index = result;
            return resume(library, table, context, random);
        }

        static execution_state start(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn& random, const response_payload<TEvent>& event, TId handler,
            execute_fn next, execution_position response_position)
        {
            context.stack().push(notification_continuation{ next, context.position() });
            prepare_single_response(event, handler, table, context,
                response_position - sizeof(execute_fn), AllowRemoved);
            return resume(library, table, context, random);
        }
    };

    template<class TSelfEvent, class TEvent, class TId>
    struct queued_removal
    {
        static execution_state begin_notification(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn& random)
        {
            const auto event = get<2>(context.stack().top<broadcast_target<TEvent>[], broadcast_progress, response_payload<TEvent>, response_return>());
            library.record_history(event, table);
            return queued_broadcast<TEvent>::resume(library, table, context, random);
        }

        static void prepare(const definition_library& library, unrestricted_table& table,
            execution_context& context, TId entity, const TEvent& event,
            execute_fn next, execution_position response_position)
        {
            const auto targets = collect_all_broadcast_targets<TEvent>(library, table);
            context.stack().push(notification_continuation{ next, context.position() });
            prepare_broadcast<TEvent>(targets, event, table, context.stack(), response_position - sizeof(execute_fn));
            context.stack().push(notification_continuation{ begin_notification, context.position() });
            prepare_single_response(TSelfEvent{}, entity, table, context, response_position - sizeof(execute_fn), true);
        }

        static execution_state start(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn& random, TId entity, const TEvent& event,
            execute_fn next, execution_position response_position)
        {
            prepare(library, table, context, entity, event, next, response_position);
            return queued_single_response<TSelfEvent, TId>::resume(library, table, context, random);
        }
    };

    constexpr std::size_t damage_index(character_id target) noexcept
    {
        return std::size_t{ target.index() } * 2 + target.player_id().index();
    }

    inline void record_damage(execution_context& context, const damage_effect& result, bool pending_dying)
    {
        static constexpr record_descriptor descriptor{ nullptr, &record_type<damage_hit>, settlement_record_kind::damage };
        auto& domain = current_domain(context);
        domain.pending_dying |= pending_dying;
        domain.damage_slots = std::max(domain.damage_slots, damage_index(result.target) + 1);
        const auto offset = store_record(context.event_records(), damage_hit{
            result.source, result.target, result.value, result.type, result.flags, result.reaction });
        register_record(context, descriptor, offset, pending_dying);
    }

    struct alignas(max_alignment) dying_slot
    {
        // Target lookup and encounter order use independent indices into the same scratch space.
        character_id ordered_target;
        optional_index lethal_hit;
        bool seen = false;
    };

    struct segment_seal_progress
    {
        execution_position resume;
        execution_position response_completion;
        std::size_t scanned;
        std::size_t count = 0;
        std::size_t cursor = 0;
        optional_index current_hit;
        optional_index last_defeat;
    };

    struct defeated_attachment_progress
    {
        character_id target;
        damage_notice damage;
        std::size_t cursor = 0;
    };

    struct active_selection_progress
    {
        execution_position resume;
        execution_position loop;
        std::array<optional_entity_id<entity_category::character>, 2> selected{};
        player_id first_player;
        std::uint8_t cursor = 0;
        bool previous_resolving_defeat_switch;
    };

    struct settlement_driver
    {
        static execution_state continue_records(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn& random)
        {
            for(;;)
            {
                auto& progress = current_settlement(context);
                const auto end = records_end(context.event_queue());
                if(progress.cursor == end)
                {
                    const auto resume = progress.resume;
                    const auto check_active = progress.check_active;
                    clear_current_domain(context);
                    if(not check_active) return context.jump(resume);
                    for(std::uint8_t index = 0; index != 2; ++index)
                    {
                        const player_id player{ index };
                        const auto active = table[player].state().active_character;
                        if(not active || table[*active].state().alive) continue;
                        context.stack().push(active_selection_progress{ .resume = resume, .loop = context.position(),
                            .first_player = table.state().active_player,
                            .previous_resolving_defeat_switch = std::exchange(table.state().resolving_defeat_switch, true) });
                        context.stack().push(player, character_id{});
                        context.advance(2 * sizeof(execute_fn));
                        return context.yield(player == player_id{ 0 }
                            ? execution_state::active_character_selection0 : execution_state::active_character_selection1);
                    }
                    return context.jump(resume);
                }
                GIVM_ASSERT(progress.cursor < end);
                const auto work = record_at<queued_work>(context.event_queue(), progress.cursor);
                progress.current = work.offset;
                progress.cursor += sizeof(queued_work);
                if(const auto state = work.execute(library, table, context, random)) return *state;
            }
        }

        template<class TEvent, bool Custom = false, bool Split = false>
        static std::optional<execution_state> process_event(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn& random)
        {
            const auto offset = current_settlement(context).current;
            auto payload = read_record<response_payload<TEvent>>(context, offset);
            auto&& event = response_event<TEvent>(payload, context);
            std::vector<broadcast_target<TEvent>> targets;
            if constexpr(Custom)
            {
                responder_collector<TEvent> collector{ library, std::as_const(table), event, targets };
                record_at<custom_notification<TEvent>>(context.event_records(), offset).collect(collector);
            }
            else append_default_targets<TEvent>(library, std::as_const(table), targets);

            if constexpr(not Split)
            {
                library.record_history(event, table);
                if(targets.empty()) return std::nullopt;
            }

            // A split notification keeps this frame under all intervening work. The
            // queue owns the cursor, so nested dispatches need no stack search.
            context.stack().push(notification_continuation{ continue_records, context.position() });
            context.stack().push(dynamic_array<broadcast_target<TEvent>>(targets), broadcast_progress{}, payload,
                response_return{ table.state().self_player, context.position() });
            if constexpr(Split) return std::nullopt;
            else return queued_broadcast<TEvent>::resume(library, table, context, random);
        }

        template<class TEvent>
        static std::optional<execution_state> dispatch(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn& random)
        {
            return queued_broadcast<TEvent>::resume(library, table, context, random);
        }

        template<class TEvent>
        static std::optional<execution_state> record_history(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn&)
        {
            auto payload = read_record<response_payload<TEvent>>(context, current_settlement(context).current);
            library.record_history(response_event<TEvent>(payload, context), table);
            return std::nullopt;
        }

        template<class TEvent, class TId, bool AllowRemoved = false>
        static std::optional<execution_state> process_single_event(const definition_library& library,
            unrestricted_table& table, execution_context& context, random_fn& random)
        {
            const auto offset = current_settlement(context).current;
            const auto record = read_record<directed_event<response_payload<TEvent>, TId>>(context, offset);
            return queued_single_response<TEvent, TId, AllowRemoved>::start(library, table, context, random,
                record.event, record.entity, continue_records, context.position() + sizeof(execute_fn));
        }

        template<class TSelfEvent, class TEvent, class TId>
        static std::optional<execution_state> process_removal(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn& random)
        {
            const auto progress = current_settlement(context);
            const auto record = read_record<directed_event<TEvent, TId>>(context, progress.current);
            return queued_removal<TSelfEvent, TEvent, TId>::start(library, table, context, random,
                record.entity, record.event, continue_records, context.position() + sizeof(execute_fn));
        }

        static std::optional<execution_state> process_deferred(const definition_library&, unrestricted_table& table,
            execution_context& context, random_fn&)
        {
            const auto progress = current_settlement(context);
            const auto record = read_record<deferred_record>(context, progress.current);
            context.stack().push(notification_continuation{ continue_records, context.position() },
                queued_response_completion{ complete_deferred },
                response_return{ table.state().self_player, context.position() + sizeof(execute_fn) });
            const auto inputs = std::span<const unsigned char>{ context.event_records().data()
                + progress.current + sizeof(deferred_record), record.input_size };
            const auto entry = context.copy_effect_inputs(record.entry, inputs);
            table.state().self_player = record.player;
            return context.enter(entry);
        }

        static execution_state complete_deferred(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn& random)
        {
            context.stack().pop<queued_response_completion, response_return>();
            return context.jump(get<0>(context.stack().top<notification_continuation>()).resume);
        }

        static bool all_defeated(const unrestricted_table& table, player_id player)
        {
            for(const auto character : table[player].characters())
                if(character.state().alive) return false;
            return true;
        }

        static execution_state finish_segment(const unrestricted_table& table, execution_context& context,
            execution_position resume)
        {
            auto& queue = context.event_queue();
            auto& domain = current_domain(context);
            const auto begin = raw_begin(queue);
            const auto end = records_end(queue);
            if(begin + domain.segment_begin != end)
            {
                for(auto offset = begin + domain.segment_begin; offset != end; offset += sizeof(raw_record))
                {
                    auto& item = record_at<raw_record>(queue, offset);
                    if(item.descriptor->kind != settlement_record_kind::hand_entry) continue;
                    const auto card = item.descriptor->type == &record_type<hand_card_added>
                        ? read_record<hand_card_added>(context, item.offset).card
                        : read_record<card_drawn>(context, item.offset).card;
                    item.in_hand_at_segment_end = static_cast<bool>(table[card]);
                }
                domain.segment_begin = end - begin;
                ++domain.segment_count;
                domain.pending_dying = false;
            }
            return context.jump(resume);
        }

        // Only lethal segments need a target index. Immediate dying responses can append
        // more hits, including hits on characters that entered during that response.
        template<dying_order Order>
        static auto scan_hits(execution_context& context)
        {
            const auto frame = context.stack().top<segment_seal_progress, substack_t>();
            const auto slots = get<1>(frame);
            while(slots.size() < current_domain(context).damage_slots * sizeof(dying_slot))
                slots.push(dying_slot{});
            const auto base = context.stack().data() + records_end(context.stack()) - slots.size();
            const auto slot = [base](std::size_t i) -> dying_slot&
            {
                return *std::launder(reinterpret_cast<dying_slot*>(base + i * sizeof(dying_slot)));
            };
            auto& progress = get<0>(frame);
            auto& queue = context.event_queue();
            for(; progress.scanned != records_end(queue); progress.scanned += sizeof(raw_record))
            {
                const auto& item = record_at<raw_record>(queue, progress.scanned);
                if constexpr(Order == dying_order::first_hit)
                {
                    if(item.descriptor->kind != settlement_record_kind::damage) continue;
                }
                else if(not item.pending_dying) continue;
                const auto id = read_record<damage_hit>(context, item.offset).target;
                auto& target = slot(damage_index(id));
                if constexpr(Order == dying_order::first_hit)
                {
                    if(not target.seen)
                    {
                        target.seen = true;
                        slot(progress.count++).ordered_target = id;
                    }
                }
                if(item.pending_dying) target.lethal_hit = item.offset;
            }
            return slot;
        }

        static void finish_dying(unrestricted_table& table, execution_context& context,
            segment_seal_progress& progress, const auto& slot)
        {
            auto& hit = record_at<damage_hit>(context.event_records(), *progress.current_hit);
            // A rescue followed by another lethal hit requires a fresh notification.
            if(slot(damage_index(hit.target)).lethal_hit) return;
            const auto target = table[hit.target];
            if(target && target.state().alive && target.state().health == 0)
            {
                auto& state = target.state();
                state.alive = false;
                state.energy = 0;
                state.aura = element_aura::none;
                hit.defeated = true;
                if(not progress.last_defeat || *progress.last_defeat < *progress.current_hit)
                    progress.last_defeat = progress.current_hit;
            }
        }

        template<dying_order Order>
        static execution_state continue_seal(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn& random)
        {
            const auto slot = scan_hits<Order>(context);
            auto& progress = get<0>(context.stack().top<segment_seal_progress, substack_t>());
            if(progress.current_hit) finish_dying(table, context, progress, slot);
            for(;;)
            {
                character_id id;
                if constexpr(Order == dying_order::first_hit)
                {
                    if(progress.cursor == progress.count)
                    {
                        for(std::size_t i = 0; i != progress.count; ++i)
                            if(slot(damage_index(slot(i).ordered_target)).lethal_hit) { progress.cursor = i; break; }
                        if(progress.cursor == progress.count) break;
                    }
                    id = slot(progress.cursor++).ordered_target;
                    if(not slot(damage_index(id)).lethal_hit) continue;
                }
                else
                {
                    if(progress.cursor == progress.scanned) break;
                    const auto& item = record_at<raw_record>(context.event_queue(), progress.cursor);
                    progress.cursor += sizeof(raw_record);
                    if(not item.pending_dying) continue;
                    id = read_record<damage_hit>(context, item.offset).target;
                    if(slot(damage_index(id)).lethal_hit != item.offset) continue;
                }
                progress.current_hit = std::exchange(slot(damage_index(id)).lethal_hit, {});
                const auto target = table[id];
                if(not target || not target.state().alive || target.state().health != 0) continue;
                const auto event = character_will_be_defeated{ id };
                const auto targets = collect_all_broadcast_targets<character_will_be_defeated>(library, table);
                return queued_broadcast<character_will_be_defeated>::start(library, table, context, random,
                    event, targets, continue_seal<Order>, progress.response_completion);
            }
            const auto resume = progress.resume;
            const auto last_defeat = progress.last_defeat;
            context.stack().pop<segment_seal_progress, substack_t>();
            if(last_defeat)
            {
                const auto player0 = all_defeated(table, player_id{ 0 });
                const auto player1 = all_defeated(table, player_id{ 1 });
                if(player0 && player1)
                {
                    if(library.simultaneous_defeat() == simultaneous_defeat_rule::both_loss)
                        return context.end_game(table, game_result::both_loss);
                    // Record offsets follow hit order even when notifications run in a different order.
                    const auto last = read_record<damage_hit>(context, *last_defeat).target.player_id();
                    return context.end_game(table, last == player_id{ 0 } ? game_result::player_0_win : game_result::player_1_win);
                }
                if(player0 || player1) return context.end_game(table, player0 ? game_result::player_1_win : game_result::player_0_win);
            }
            return finish_segment(table, context, resume);
        }

        static execution_state seal(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn& random, execution_position resume, execution_position completion)
        {
            const auto& domain = current_domain(context);
            if(not domain.pending_dying) return finish_segment(table, context, resume);
            const auto begin = raw_begin(context.event_queue()) + domain.segment_begin;
            segment_seal_progress progress{ resume, completion, begin };
            if(library.dying() == dying_order::lethal_hit)
            {
                progress.cursor = begin;
                context.stack().push(progress, substack());
                return continue_seal<dying_order::lethal_hit>(library, table, context, random);
            }
            context.stack().push(progress, substack());
            return continue_seal<dying_order::first_hit>(library, table, context, random);
        }

        static std::optional<execution_state> finish_skill(const definition_library&, unrestricted_table& table,
            execution_context& context, random_fn&)
        {
            const auto offset = current_settlement(context).current;
            const auto player = read_record<skill_used>(context, offset).skill.character_id().player_id();
            auto& status = table[player].state().plunging;
            if(status == plunging_status::consumed) status = plunging_status::none;
            return std::nullopt;
        }

        static std::optional<execution_state> finish_round(const definition_library&, unrestricted_table& table,
            execution_context&, random_fn&)
        {
            table[player_id{ 0 }].state().plunging = plunging_status::none;
            table[player_id{ 1 }].state().plunging = plunging_status::none;
            return std::nullopt;
        }

        static std::optional<execution_state> process_cleanup(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn& random)
        {
            const damage_notice notice{ current_settlement(context).current, true };
            context.stack().push(notification_continuation{ continue_records, context.position() });
            context.stack().push(defeated_attachment_progress{ notice.event(context.event_records()).target, notice });
            return clear_defeated_attachments(library, table, context, random);
        }

        static execution_state clear_defeated_attachments(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn& random)
        {
            auto& progress = get<0>(context.stack().top<defeated_attachment_progress>());
            const auto attachments = table[progress.target].template attachments<false>();
            while(progress.cursor != attachments.size())
            {
                const auto attachment = attachments[progress.cursor++];
                if(not attachment) continue;
                const auto id = attachment.id();
                attachment.erase();
                using removal = queued_removal<this_attachment_remove, attachment_removed, attachment_id>;
                const auto position = context.position() + sizeof(execute_fn);
                if(not library[attachment.definition_id()].can_handle<this_character_defeated, entity_category::attachment>())
                    return removal::start(library, table, context, random, id, attachment_removed{ id },
                        clear_defeated_attachments, position);

                const auto notice = progress.damage;
                removal::prepare(library, table, context, id, attachment_removed{ id }, clear_defeated_attachments, position);
                return queued_single_response<this_character_defeated, attachment_id>::start(library, table, context,
                    random, notice, id, queued_single_response<this_attachment_remove, attachment_id>::resume, position);
            }
            context.stack().pop<defeated_attachment_progress>();
            return context.jump(get<0>(context.stack().top<notification_continuation>()).resume);
        }

        static execution_state start_records(execution_context& context, execution_position resume,
            execution_position loop, bool check_active)
        {
            const auto& queue = context.event_queue();
            const auto size = get<0>(queue.top<substack_t>()).size();
            if(size == 0 && not check_active)
            {
                clear_current_domain(context);
                return context.jump(resume);
            }
            current_settlement(context) = { records_end(queue) - size, 0, resume, check_active };
            context.stack().push(notification_continuation{ continue_records, loop });
            return context.jump(loop);
        }

        static execution_state begin(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn& random)
        {
            return seal(library, table, context, random, context.position() + sizeof(execute_fn),
                context.position() + 3 * sizeof(execute_fn));
        }

        template<damage_summary_scope Scope>
        static execution_state start(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn&)
        {
            auto& queue = context.event_queue();
            auto& storage = context.event_records();
            const auto begin = raw_begin(queue);
            const auto count = (records_end(queue) - begin) / sizeof(raw_record);
            const settlement_view input{ library, std::as_const(table), storage, queue,
                begin, count, current_domain(context).segment_count, current_domain(context).damage_slots, Scope };
            // Output has its own substack. The frozen input remains accessible by offset
            // even when a custom arranger emits more work than the original record count.
            queue.push(settlement_progress{}, substack());
            settlement_writer output{ storage, queue, context.stack() };
            library.settlement()(input, output);
            return start_records(context, context.position() + 5 * sizeof(execute_fn),
                context.position() + sizeof(execute_fn), output.check_active_);
        }

        static execution_state accept_active_selection(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn& random)
        {
            const auto frame = context.stack().top<player_id, character_id>();
            const auto player = get<0>(frame);
            const auto selected = get<1>(frame);
            context.stack().pop<player_id, character_id>();
            get<0>(context.stack().top<active_selection_progress>()).selected[player.index()] = selected;
            for(std::uint8_t index = player.index() + 1; index != 2; ++index)
            {
                const player_id next{ index };
                const auto active = table[next].state().active_character;
                if(not active || table[*active].state().alive) continue;
                context.stack().push(next, character_id{});
                return context.yield(next == player_id{ 0 }
                    ? execution_state::active_character_selection0 : execution_state::active_character_selection1);
            }
            return context.enter_next();
        }

        static execution_state apply_active_selections(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn& random)
        {
            auto& progress = get<0>(context.stack().top<active_selection_progress>());
            while(progress.cursor != 2)
            {
                const auto player = progress.cursor++ == 0 ? progress.first_player : other_player(progress.first_player);
                if(not progress.selected[player.index()]) continue;
                const auto selected = *progress.selected[player.index()];
                auto& state = table[player].state();
                const auto previous = state.active_character;
                state.active_character = selected;
                state.plunging = plunging_status::eligible;
                context.event_queue().push(settlement_progress{}, substack());
                settlement_writer output{ context.event_records(), context.event_queue(), context.stack() };
                output.broadcast(active_character_changed{ selected, previous });
                return start_records(context, context.position(), progress.loop, false);
            }
            const auto resume = progress.resume;
            table.state().resolving_defeat_switch = progress.previous_resolving_defeat_switch;
            context.stack().pop<active_selection_progress>();
            return context.jump(resume);
        }
    };

    inline execution_state begin_settlement(const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn& random)
    {
        return settlement_driver::begin(library, table, context, random);
    }

    template<queued_event TEvent>
    void append_event_record(execution_context& context, const TEvent& event)
    {
        using kind = settlement_record_kind;
        constexpr auto delivery = std::same_as<TEvent, hand_card_added> || std::same_as<TEvent, card_drawn>
            ? kind::hand_entry : kind::broadcast;
        static constexpr record_descriptor descriptor{
            settlement_driver::process_event<TEvent>, &record_type<TEvent>, delivery };
        const auto offset = store_record(context.event_records(), event);
        register_record(context, descriptor, offset);
        if constexpr(std::same_as<TEvent, skill_used>)
        {
            static constexpr record_descriptor finish{ settlement_driver::finish_skill, &record_type<TEvent>, kind::finish_skill };
            register_record(context, finish, offset);
        }
        else if constexpr(std::same_as<TEvent, round_ended>)
        {
            static constexpr record_descriptor finish{ settlement_driver::finish_round, &record_type<TEvent>, kind::finish_round };
            register_record(context, finish, offset);
        }
    }

    enum class hand_entry_kind : std::uint8_t { added, drawn };

    inline void record_hand_entry(execution_context& context, hand_card_id card, hand_entry_kind kind, bool overflow)
    {
        if(kind == hand_entry_kind::added) append_event_record(context, hand_card_added{ card, overflow });
        else append_event_record(context, card_drawn{ card, overflow });
    }

    template<queued_event TEvent, class TId>
    void append_single_event_record(execution_context& context, TId entity, const TEvent& event)
    {
        using record = directed_event<TEvent, TId>;
        static constexpr record_descriptor descriptor{ settlement_driver::process_single_event<TEvent, TId>,
            &record_type<TEvent>, settlement_record_kind::single, TId::category, offsetof(record, entity) };
        register_record(context, descriptor, store_record(context.event_records(), record{ event, entity }));
    }

    template<queued_event TSelfEvent, queued_event TEvent, class TId>
    void append_removal_record(execution_context& context, TId entity, const TEvent& event)
    {
        using record = directed_event<TEvent, TId>;
        static constexpr record_descriptor descriptor{ settlement_driver::process_removal<TSelfEvent, TEvent, TId>,
            &record_type<TEvent>, settlement_record_kind::removal, TId::category, offsetof(record, entity) };
        register_record(context, descriptor, store_record(context.event_records(), record{ event, entity }));
    }

    inline void append_deferred_record(execution_context& context, normal_effect entry, optional_player_id player,
        std::span<const unsigned char> inputs)
    {
        static constexpr record_descriptor descriptor{
            settlement_driver::process_deferred, nullptr, settlement_record_kind::deferred_effect };
        append_variable_record(context, descriptor, deferred_record{ entry, player, inputs.size() }, inputs);
    }

    inline void compile_settlement(program_writer& writer, execute_fn begin,
        damage_summary_scope scope = damage_summary_scope::settlement)
    {
        writer.write(begin);
        writer.write(execute_fn{ scope == damage_summary_scope::settlement
            ? settlement_driver::start<damage_summary_scope::settlement>
            : settlement_driver::start<damage_summary_scope::segment> });
        writer.write(execute_fn{ resume_notification });
        writer.write(execute_fn{ complete_queued_response });
        writer.write(execute_fn{ settlement_driver::accept_active_selection });
        writer.write(execute_fn{ settlement_driver::apply_active_selections });
    }
}

#include <givm/macro_undef.hpp>

#endif
