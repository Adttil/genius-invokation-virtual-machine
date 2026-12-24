#include <array>
#include <cstdint>
#include <limits>
#include <ranges>
#include <string_view>
#include <tuple>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <givm/givm.hpp>

#include "../../table/test_definition_library.hpp"
#include "../test_character_source.hpp"

namespace givm_test::executor_instructions::routine_selection
{
namespace
{
    using namespace givm;
    constexpr player_id first{ 0 }, second{ 1 };
    constexpr character_id actor{ first, 0 }, opponent{ second, 0 };
    constexpr std::size_t option_count = 257;
    using trace = std::vector<char>;

    template<class T>
    concept sees_options = requires(T view) { view.options(); view.selection_validate(0); };
    template<class T>
    concept can_select = requires(T view, const definition_library& library, givm::table& board)
    {
        view.select(library, board, givm_test::zero_random, 0);
    };

    using owner_view = execution_view<execution_state::selection1, role::player1>;
    using other_view = execution_view<execution_state::selection1, role::player0>;
    using spectator_view = execution_view<execution_state::selection1, role::spectator>;
    static_assert(sees_options<owner_view> && can_select<owner_view>);
    static_assert(!sees_options<other_view> && !can_select<other_view>);
    static_assert(sees_options<spectator_view> && !can_select<spectator_view>);
    static_assert(entity_categories_of<definition_category::routine>.empty());

    struct request_source
    {
        static constexpr auto category = definition_category::support;
        struct definition_type { routine_definition_id routine; card_definition_id reward; immediate_effect request; };
        std::string_view name() const { return "Request"; }
        auto routine_dependencies() const { return std::array<std::string_view, 1>{ "Choose" }; }
        auto card_dependencies() const { return std::array<std::string_view, 1>{ "Reward" }; }
        definition_type compile(definition_compile_context& context) const
        {
            const auto routine = *context.resolve_id<definition_category::routine>("Choose");
            CHECK(context[routine].can_handle<this_routine_call>());
            return { routine, *context.resolve_id<definition_category::card>("Reward"),
                context.add_immediate_effect(givm::select{}, givm::select{}, defer_routine{}) };
        }
        static immediate_effect handle(const definition_type& data, this_support_enter&,
            immediate_handle_context<support_view>& context, std::uint32_t)
        {
            const auto source = context.entity().id();
            std::vector<routine_call> options;
            for(std::uint32_t i = 0; i < option_count; ++i)
                options.push_back({ data.routine, data.reward, i });
            const action_targets targets{ actor, opponent };
            return context.invoke(data.request, select_input{ first, source, {} },
                select_input{ second, source, options, targets },
                defer_routine_input{ first, source, { data.routine }, targets });
        }
    };

    struct routine_source
    {
        static constexpr auto category = definition_category::routine;
        struct definition_type { trace* log; normal_effect choose, create; };
        trace* log;
        std::string_view name() const { return "Choose"; }
        definition_type compile(definition_compile_context& context) const
        {
            return { log, context.add_normal_effect(givm::select{}, return_response{ .index = 1 }),
                context.add_normal_effect(givm::create_hand_card{}) };
        }
        static normal_effect handle(const definition_type& data, this_routine_call& event,
            handle_context<player_view>& context, std::uint32_t index)
        {
            const auto player = context.entity().id();
            CHECK(event.source == effect_source_id{ support_id{ first, 0 } });
            CHECK(event.targets == action_targets{ actor, opponent });
            CHECK(std::ranges::empty(context.table()[first].supports()));
            CHECK(character_target{ relative_character_target{} }.resolve(context) ==
                optional_character_id{ player == first ? actor : opponent });
            if(!event.call.definition)
            {
                CHECK(player == first);
                data.log->push_back('D');
                return {};
            }
            if(event.call.counter == 0)
            {
                data.log->push_back('C');
                return context.invoke(data.create, create_hand_card_input{ player,
                    event.call.definition.get<card_definition_id>() });
            }
            CHECK(event.call.counter == option_count - 1);
            CHECK(player == second);
            if(index == 1)
            {
                data.log->push_back('R');
                return {};
            }
            data.log->push_back('N');
            const std::array options{ routine_call{ event.call.routine, event.call.definition } };
            return context.invoke(data.choose, select_input{ first, event.source, options, event.targets });
        }
    };

    struct reward_source
    {
        static constexpr auto category = definition_category::card;
        struct definition_type { trace* log; };
        trace* log;
        std::string_view name() const { return "Reward"; }
        definition_type compile(definition_compile_context&) const { return { log }; }
        static normal_effect handle(const definition_type& data, hand_card_added&,
            handle_context<hand_card_view>&, std::uint32_t)
        {
            data.log->push_back('H');
            return {};
        }
        static normal_effect handle(const definition_type& data, selected& event,
            handle_context<hand_card_view>&, std::uint32_t)
        {
            data.log->push_back(event.player == first ? '0' : '1');
            return {};
        }
    };
}

TEST_CASE("selection owns the options across copies, nested choices and removal of the source", "[select][routine]")
{
    using namespace givm;
    const auto mode = GENERATE(compile_mode::normal, compile_mode::observed);
    trace log;
    const auto [library, ids] = givm::test::compile_definitions_with_program(mode,
        std::tuple{ add_support{ .definition = support_definition_id{ 0 } },
            remove_support{ .definition = support_definition_id{ 0 } }, settle{}, end_game{ game_result::both_loss } },
        std::tuple{}, request_source{}, routine_source{ &log }, reward_source{ &log },
        givm::test::initialized_character_source{ "Actor" }, givm::test::initialized_character_source{ "Opponent" });
    const auto routine = ids.get_id<definition_category::routine>("Choose");
    const auto reward = ids.get_id<definition_category::card>("Reward");
    CHECK(library[routine].can_handle<this_routine_call, entity_category::player>());
    givm::table board{ { .self_player = first }, { .active_character = actor }, { .active_character = opponent } };
    load_deck(board, library, { .characters = { ids.get_id<definition_category::character>("Actor") } },
        { .characters = { ids.get_id<definition_category::character>("Opponent") } });
    givm::executor execution;
    auto random = [] { return std::uint32_t{}; };
    REQUIRE(execution.start(library, board).resume(library, board, random) == execution_state::selection1);
    const auto view = execution.view_in<execution_state::selection1, role::player1>();
    const auto spectator = execution.view_in<execution_state::selection1, role::spectator>();
    CHECK(execution.view_in<execution_state::selection1, role::player0>().player() == second);
    REQUIRE(view.options().size() == option_count);
    CHECK(spectator.options().data() == view.options().data());
    CHECK(view.options().back().routine == routine);
    CHECK(view.options().back().definition.get<card_definition_id>() == reward);
    CHECK(view.options().back().counter == option_count - 1);
    CHECK(view.selection_validate(option_count - 1));
    CHECK_FALSE(view.selection_validate(option_count));
    CHECK_FALSE(view.selection_validate(std::numeric_limits<std::size_t>::max()));
#ifndef NDEBUG
    CHECK_THROWS_AS(view.select(library, board, random, option_count), view_input_error<view_index_out_of_range>);
#endif
    auto copy = execution;
    auto copied_board = board;
    const auto copied_view = copy.view_in<execution_state::selection1>();
    CHECK(copied_view.options().data() != view.options().data());
    REQUIRE(view.select(library, board, random, 0) == execution_state::finished);
    CHECK(board[second].hand_card_count() == 1);
    CHECK(log == trace{ 'C', 'H', '1', 'D' });
#ifndef NDEBUG
    CHECK_THROWS_AS(view.options(), execution_view_error);
#endif
    log.clear();
    REQUIRE(copied_view.select(library, copied_board, random, option_count - 1) == execution_state::selection0);
    CHECK(log == trace{ 'N' });
    const auto nested = copy.view_in<execution_state::selection0>();
    REQUIRE(nested.options().size() == 1);
    REQUIRE(nested.select(library, copied_board, random, 0) == execution_state::finished);
    CHECK(copied_board[first].hand_card_count() == 1);
    CHECK(copied_board[second].hand_card_count() == 0);
    CHECK(log == trace{ 'N', 'C', 'H', '0', 'R', '1', 'D' });
}

TEST_CASE("root programs cannot consume select or defer_routine inputs", "[select][routine]")
{
    const auto sources = givm_test::make_source_library();
    const auto result = givm::compile(sources, givm_test::basic_sources,
        std::tuple{ givm::select{}, givm::defer_routine{} }, std::tuple{}, { .mode = givm::compile_mode::normal });
    REQUIRE_FALSE(result);
    REQUIRE(result.error().size() == 2);
    CHECK(std::holds_alternative<givm::select_error>(result.error()[0].reason));
    CHECK(std::holds_alternative<givm::defer_routine_error>(result.error()[1].reason));
}
}
