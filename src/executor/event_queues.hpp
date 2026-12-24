#ifndef GIVM_PRIVATE_EXECUTOR_EVENT_QUEUES_HPP
#define GIVM_PRIVATE_EXECUTOR_EVENT_QUEUES_HPP

#include <givm/executor/executor.hpp>
#include <givm/executor/settlement.hpp>
#include "program_writer.hpp"

namespace givm::detail
{
    inline constexpr std::size_t settlement_instruction_count = 6;
    inline constexpr std::size_t settlement_extent = settlement_instruction_count * sizeof(execute_fn);

    struct deferred_record
    {
        normal_effect entry;
        optional_player_id player;
        std::size_t input_size;
    };

    struct queued_response_completion
    {
        execute_fn complete;
    };

    struct settlement_progress
    {
        std::size_t cursor;
        std::size_t current;
        execution_position resume;
        bool check_active;
    };

    inline auto& current_settlement(execution_context& context) noexcept
    {
        return get<0>(context.event_queue().top<settlement_progress, substack_t>());
    }

    inline auto& current_domain(execution_context& context) noexcept
    {
        return get<0>(context.event_queue().top<event_domain, substack_t>());
    }

    inline std::size_t raw_begin(const frame_stack& queue) noexcept
    {
        return records_end(queue) - get<1>(queue.top<event_domain, substack_t>()).size();
    }

    inline void register_record(execution_context& context, const record_descriptor& descriptor,
        std::size_t offset, bool pending_dying = false)
    {
        const auto frame = context.event_queue().top<event_domain, substack_t>();
        get<1>(frame).push(raw_record{ &descriptor, offset, get<0>(frame).segment_count, false, pending_dying });
    }

    template<class T>
    void append_variable_record(execution_context& context, const record_descriptor& descriptor,
        const T& record, std::span<const unsigned char> payload)
    {
        auto& storage = context.event_records();
        const auto offset = store_record(storage, record);
        if(not payload.empty())
            get<0>(storage.top<substack_t>()).push(dynamic_array<unsigned char>(payload));
        register_record(context, descriptor, offset);
    }

    template<class T>
    T read_record(const execution_context& context, std::size_t offset) noexcept
    {
        return record_at<T>(context.event_records(), offset);
    }

    template<bool Independent>
    void begin_response(execution_context& context)
    {
        if constexpr(Independent)
        {
            context.event_records().push(substack());
            context.event_queue().push(event_domain{}, substack());
        }
    }

    template<bool Independent>
    void end_response(execution_context& context)
    {
        if constexpr(Independent)
        {
            context.event_records().pop<substack_t>();
            context.event_queue().pop<event_domain, substack_t>();
        }
    }

    inline void clear_current_domain(execution_context& context)
    {
        context.event_queue().pop<settlement_progress, substack_t>();
        end_response<true>(context);
        begin_response<true>(context);
    }
}

#endif
