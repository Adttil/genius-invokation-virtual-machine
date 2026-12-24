#ifndef GIVM_EXECUTOR_VIEWS_SELECTION_HPP
#define GIVM_EXECUTOR_VIEWS_SELECTION_HPP

#include <span>
#include <utility>

#include "../executor.hpp"

namespace givm::detail
{
    // Offsets into the event records survive both relocation and executor copies.
    struct selection_window
    {
        std::size_t offset;
        std::size_t count;
        std::size_t selection = 0;

        std::span<const routine_call> options(const execution_context& context) const noexcept
        {
            return { reinterpret_cast<const routine_call*>(context.event_records().data() + offset), count };
        }
    };
}

namespace givm
{
    template<execution_state State>
    requires (State == execution_state::selection0 || State == execution_state::selection1)
    class execution_view<State, role::full>
    {
        detail::selection_window& window() const noexcept(detail::view_checks_disabled)
        {
#ifndef NDEBUG
            executor_->validate_view<State>(version_);
#endif
            const auto frames = executor_->context_.stack().top<
                frame<detail::selection_window>, frame<detail::notification_continuation>>();
            return get<0>(std::get<0>(frames));
        }

    public:
        static constexpr execution_state state = State;
        static constexpr givm::role access_role = role::full;
        static constexpr bool accepts_input = true;

        static constexpr player_id player() noexcept
        {
            return player_id{ static_cast<unsigned>(State) & 1u };
        }

        std::span<const routine_call> options() const noexcept(detail::view_checks_disabled)
        {
            return window().options(executor_->context_);
        }

        bool selection_validate(std::size_t index) const noexcept(detail::view_checks_disabled)
        {
            return index < window().count;
        }

        template<class TRandom>
        execution_state select(const definition_library& library, table& card_table, TRandom& random,
            std::size_t index) const
        {
            auto& input = window();
#ifndef NDEBUG
            if(index >= input.count)
                throw view_input_error{ "selection.select", view_index_out_of_range{ "options", index, input.count } };
#endif
            input.selection = index;
            return executor_->advance(library, card_table, random);
        }

    private:
        friend class executor;
        template<execution_state, role> friend class execution_view;
        constexpr explicit execution_view(executor& owner
#ifndef NDEBUG
            , std::size_t version
#endif
        ) noexcept : executor_{ &owner }
#ifndef NDEBUG
            , version_{ version }
#endif
        {}
        executor* executor_;
#ifndef NDEBUG
        std::size_t version_;
#endif
    };

    template<execution_state State, role Role>
    requires ((State == execution_state::selection0 || State == execution_state::selection1)
        && Role != role::full && detail::accepts_input<State, Role>)
    class execution_view<State, Role> : private execution_view<State, role::full>
    {
        using base = execution_view<State, role::full>;

    public:
        static constexpr execution_state state = State;
        static constexpr givm::role access_role = Role;
        static constexpr bool accepts_input = true;
        using base::player;
        using base::options;
        using base::selection_validate;
        using base::select;

    private:
        friend class executor;
        using base::base;
    };

    template<execution_state State>
    requires (State == execution_state::selection0 || State == execution_state::selection1)
    class execution_view<State, role::spectator> : private execution_view<State, role::full>
    {
        using base = execution_view<State, role::full>;

    public:
        static constexpr execution_state state = State;
        static constexpr givm::role access_role = role::spectator;
        static constexpr bool accepts_input = false;
        using base::player;
        using base::options;
        using base::selection_validate;

    private:
        friend class executor;
        using base::base;
    };

    template<execution_state State, role Role>
    requires ((State == execution_state::selection0 || State == execution_state::selection1)
        && detail::player_role<Role> && !detail::accepts_input<State, Role>)
    class execution_view<State, Role> : private execution_view<State, role::full>
    {
        using base = execution_view<State, role::full>;

    public:
        static constexpr execution_state state = State;
        static constexpr givm::role access_role = Role;
        static constexpr bool accepts_input = false;
        using base::player;

    private:
        friend class executor;
        using base::base;
    };
}

#endif
