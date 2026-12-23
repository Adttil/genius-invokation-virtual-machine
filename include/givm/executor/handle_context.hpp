#ifndef GIVM_EXECUTOR_HANDLE_CONTEXT_HPP
#define GIVM_EXECUTOR_HANDLE_CONTEXT_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <span>
#include <tuple>
#include <type_traits>
#include <utility>
#include "effect_input_error.hpp"

#include "../definition_common.hpp"
#include "../utils/stack.hpp"
#include "random_fn.hpp"
#include "library.hpp"

namespace givm::detail
{
    template<command_input T>
    auto snapshot_invocation_input(const T& input) { return input; }

    inline auto snapshot_invocation_input(const defer_effect_input& input) noexcept
    {
        return std::cref(input);
    }

    template<std::size_t Index, class F>
    void visit_action_targets(const table& table, action_targets targets, const F& consider)
    {
        const auto visit = [&](action_target_id target)
        {
            targets[Index] = target;
            if(not consider(targets)) return;
            if constexpr(Index + 1 < std::tuple_size_v<action_targets>)
                visit_action_targets<Index + 1>(table, targets, consider);
        };
        for(auto player : table.players())
        {
            for(auto character : player.characters()) visit(character.id());
            for(auto support : player.supports()) visit(support.id());
            for(auto summon : player.summons()) visit(summon.id());
        }
    }

    template<class TValidation, class TView>
    bool sample_action_targets(const definition_library& library, TView source, random_fn& random, action_targets& result)
    {
        const auto definition = library[source.definition_id()];
        const auto& table = source.table();
        std::size_t count = 0;
        const auto consider = [&](const action_targets& targets)
        {
            const auto validation = definition.query(TValidation{ source, table, library, targets });
            if(validation == target_validation::valid_complete || validation == target_validation::valid_complete_or_continue)
            {
                // Reservoir sampling keeps one complete combination, including the empty one.
                if(++count == 1 || (static_cast<std::uint64_t>(random()) * count >> 32) == 0)
                    result = targets;
            }
            return validation == target_validation::valid_incomplete || validation == target_validation::valid_complete_or_continue;
        };
        if(consider({})) visit_action_targets<0>(table, {}, consider);
        return count != 0;
    }
}

namespace givm
{
    template<event_category Category>
    class effect_invoker
    {
    public:
        [[nodiscard]] effect<Category> operator()(effect<Category> entry, const effect_inputs& inputs)
        {
            return invoke_packed(entry, inputs);
        }

        template<detail::command_input... T>
        [[nodiscard]] effect<Category> operator()(effect<Category> entry, T&&... inputs)
        {
            return invoke_values(entry, std::forward<T>(inputs)...);
        }

    private:
#ifndef NDEBUG
        void validate_invocation(effect<Category> entry, const detail::debug_effect_info& info)
        {
            if(invoked_) throw effect_input_error{ repeated_effect_invocation{}, info.source, info.effect_index };
            invoked_ = entry;
            info_ = &info;
        }

        void validate_return(effect<Category> result) const
        {
            if(invoked_ == result) return;
            if(not invoked_)
            {
                // A parameterless effect may be returned directly.
                (void)detail::effect_input_validator{ debug_ }.validate(result, {});
                return;
            }
            throw effect_input_error{ invalid_effect::unexpected_return, info_->source, info_->effect_index };
        }
#endif

        // Payment caches and delayed records contain complete, already checked frames.
        template<event_category Other>
        effect<Other> copy_inputs(effect<Other> entry, std::span<const unsigned char> inputs)
        {
            detail::append_input_bytes(stack_, inputs);
            return entry;
        }

        effect<Category> invoke_packed(effect<Category> entry, const effect_inputs& inputs)
        {
#ifndef NDEBUG
            const auto descriptions = inputs.descriptions();
            const auto& info = detail::effect_input_validator{ debug_ }.validate(entry, descriptions);
            validate_invocation(entry, info);
#endif
            if constexpr(Category == event_category::preview)
            {
                auto destination = get<0>(stack_.top<substack_t>());
                detail::append_input_bytes(destination, inputs.bytes());
            }
            else detail::append_input_bytes(stack_, inputs.bytes());
            return entry;
        }

        template<class... T>
        effect<Category> invoke_values(effect<Category> entry, const T&... inputs)
        {
#ifndef NDEBUG
            constexpr std::array<std::size_t, sizeof...(T)> markers{ detail::command_input_types::index_of<T>()... };
            const detail::effect_input_validator validator{ debug_ };
            const auto& info = validator.validate_parameters(entry, markers.size(), [&](std::size_t index) { return markers[index]; });
            (validator.validate_value(inputs), ...);
            validate_invocation(entry, info);
#endif
            // Snapshot scalar inputs before stack growth. Owned deferred inputs are
            // borrowed for this call; their independent storage cannot move with stack_.
            const auto values = std::make_tuple(detail::snapshot_invocation_input(inputs)...);
            const auto push = [&]<class TDestination>(TDestination& destination)
            {
                [&]<std::size_t... I>(std::index_sequence<I...>)
                {
                    (detail::push_command_input(destination, std::get<sizeof...(T) - 1 - I>(values)), ...);
                }(std::index_sequence_for<T...>{});
            };
            if constexpr(Category == event_category::preview)
            {
                auto destination = get<0>(stack_.top<substack_t>());
                push(destination);
            }
            else push(stack_);
            return entry;
        }

        friend class detail::execution_context;
        friend class definition_library;

        explicit effect_invoker(frame_stack& stack
#ifndef NDEBUG
            , detail::effect_debug_view debug
#endif
        ) noexcept
        : stack_{ stack }
#ifndef NDEBUG
        , debug_{ debug }
#endif
        {}

        frame_stack& stack_;
#ifndef NDEBUG
        detail::effect_debug_view debug_;
        effect<Category> invoked_{};
        const detail::debug_effect_info* info_ = nullptr;
#endif
    };

    template<class TEntity, event_category Category>
    class handle_context
    {
    public:
        handle_context(const handle_context&) = delete;
        handle_context& operator=(const handle_context&) = delete;

        const definition_library& library() const noexcept { return library_; }

        const TEntity& entity() const noexcept { return entity_; }

        const givm::table& table() const noexcept { return entity_.table(); }

        std::uint32_t random() const requires (Category != event_category::preview) { return (*random_)(); }

        [[nodiscard]] bool random_targets(hand_card_view card, action_targets& result) const
            requires (Category != event_category::preview)
        {
            return detail::sample_action_targets<card_target_validation>(library_, card, *random_, result);
        }

        [[nodiscard]] bool random_targets(skill_view skill, action_targets& result) const
            requires (Category != event_category::preview)
        {
            return detail::sample_action_targets<skill_target_validation>(library_, skill, *random_, result);
        }

        [[nodiscard]] bool random_targets(attachment_view technique, action_targets& result) const
            requires (Category != event_category::preview)
        {
            return detail::sample_action_targets<technique_target_validation>(library_, technique, *random_, result);
        }

        template<definition_category TCategory, class TQuery>
            requires requires { supported_queries<TCategory>::template index_of<TQuery>(); }
        TQuery::result_t query(definition_id<TCategory> id, const TQuery& parameters) const
        {
            return library_.query(id, parameters);
        }

        [[nodiscard]] effect<Category> invoke(effect<Category> entry, const effect_inputs& inputs)
        {
            return invoker_(entry, inputs);
        }

        template<detail::command_input... T>
        [[nodiscard]] effect<Category> invoke(effect<Category> entry, T&&... inputs)
        {
            return invoker_(entry, std::forward<T>(inputs)...);
        }

    private:
        friend class detail::execution_context;
        friend class definition_library;

        using random_storage = std::conditional_t<Category == event_category::preview, std::monostate, random_fn*>;

        handle_context(const definition_library& library, TEntity entity, random_storage random,
            effect_invoker<Category> invoker) noexcept
        : library_{ library }, entity_{ entity }, random_{ random }, invoker_{ invoker }
        {}

        const definition_library& library_;
        TEntity entity_;
#ifdef _MSC_VER
        [[msvc::no_unique_address]]
#else
        [[no_unique_address]]
#endif
        random_storage random_;
        effect_invoker<Category> invoker_;
    };

    template<class TEntity>
    using normal_handle_context = handle_context<TEntity, event_category::normal>;
    template<class TEntity>
    using immediate_handle_context = handle_context<TEntity, event_category::immediate>;
    template<class TEntity>
    using preview_handle_context = handle_context<TEntity, event_category::preview>;
}

#endif
