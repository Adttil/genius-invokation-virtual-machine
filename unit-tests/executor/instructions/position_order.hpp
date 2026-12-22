#include <cstdint>
#include <string_view>
#include <tuple>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <givm/executor.hpp>

#include "../../table/test_definition_library.hpp"
#include "../test_character_source.hpp"

namespace givm_test::executor_instructions::position_order
{
namespace
{
    using namespace givm;
    constexpr player_id owner{ 0 }, opponent{ 1 };
    constexpr character_id first{ owner, 0 }, second{ owner, 1 }, third{ owner, 2 };
    constexpr character_id enemy{ opponent, 0 };
    constexpr givm::swap_character_positions swap_front{
        .first = { relative_player::self, 0 }, .second = { relative_player::self, 1 } };

    struct position_source
    {
        static constexpr auto category = definition_category::character;
        struct definition_type
        {
            std::vector<character_id>* order;
            normal_effect swap;
        };
        std::vector<character_id>* order;

        std::string_view name() const { return "PositionObserver"; }
        definition_type compile(definition_compile_context& context) const
        {
            return { order, context.add_normal_effect(givm::swap_character_positions{}) };
        }
        static character_state query(const definition_type&, const character_initial_state&)
        {
            return { .max_health = 10, .health = 10 };
        }
        static normal_effect handle(const definition_type& data, round_started&,
            handle_context<skill_view>& context, std::uint32_t)
        {
            data.order->push_back(context.entity().character().id());
            if(data.order->size() == 1)
                return context.invoke(data.swap, swap_character_positions_input{ first, second });
            return {};
        }
    };
}

TEST_CASE("swapping during a broadcast affects the next broadcast and group targeting", "[swap_character_positions][broadcast]")
{
    const auto mode = GENERATE(compile_mode::normal, compile_mode::observed);
    std::vector<character_id> order;
    const auto source = test::with_passive_skill(position_source{ &order });
    const auto [library, ids] = test::compile_definitions_with_program(mode, std::tuple{
        givm::start_round{}, settle{}, givm::start_round{}, settle{},
        givm::deal_damage{ .target = { relative_player::self, 0, character_selection::others },
            .value = 1, .type = damage_type::piercing },
        settle{}, givm::end_game{ game_result::both_loss } }, std::tuple{}, source);
    const auto id = ids.get_id<definition_category::character>(source.name());
    givm::table board{ { .self_player = owner }, { .active_character = first } };
    load_deck(board, library, { .characters = { id, id, id } }, {});
    executor_driver execution;
    execution.start(library, board);
    const auto advance = [&] { return execution.advance(library, board, zero_random); };
    if(mode == compile_mode::observed)
    {
        for(const auto expected : { third, second })
        {
            REQUIRE(advance() == execution_state::health_reduced);
            CHECK(execution.view_in<execution_state::health_reduced>().target() == expected);
        }
    }
    REQUIRE(advance() == execution_state::finished);
    CHECK(order == std::vector{ first, second, third, first, third, second });
    CHECK(board[owner].state().active_character == first);
    CHECK(board[first].state().health == 10);
    CHECK(board[second].state().health == 9);
    CHECK(board[third].state().health == 9);
    CHECK(character_target{ second }.resolve(board, owner) == second);
    CHECK(character_target{ relative_character_target{ relative_player::self, -1 } }.resolve(board, owner) == second);
    CHECK(character_target{ relative_character_target{ relative_player::opponent, 1 } }.resolve(board, opponent) == third);
}

TEST_CASE("overloaded switches from the active character's current position", "[swap_character_positions][overloaded]")
{
    const test::initialized_character_source defender{ "Electro", { .max_health = 10, .health = 10,
        .aura = element_aura::electro } };
    const auto [library, ids] = test::compile_definitions_with_program(compile_mode::normal,
        std::tuple{ swap_front, givm::deal_damage{ .source = { relative_player::opponent, 0 },
            .target = { relative_player::self, 0 }, .value = 1, .type = damage_type::pyro },
            settle{}, givm::end_game{ game_result::both_loss } }, std::tuple{}, defender);
    const auto id = ids.get_id<definition_category::character>(defender.name());
    givm::table board{ { .self_player = owner }, { .active_character = first }, { .active_character = enemy } };
    load_deck(board, library, { .characters = { id, id, id } }, { .characters = { id } });
    givm::executor execution;
    REQUIRE(execution.start(library, board).resume(library, board, zero_random) == execution_state::finished);
    CHECK(board[first].state().health == 7);
    CHECK(board[owner].state().active_character == third);
}

TEST_CASE("prioritized targeting follows position and defeat selection validates identity", "[swap_character_positions][dying]")
{
    const test::initialized_character_source defender;
    const auto [library, ids] = test::compile_definitions_with_program(compile_mode::normal,
        std::tuple{ swap_front, givm::deal_damage{ .source = { relative_player::opponent, 0 },
            .target = { relative_player::self, 0 }, .value = 10, .type = damage_type::physical },
            settle{}, givm::end_game{ game_result::both_loss } }, std::tuple{}, defender);
    const auto id = ids.get_id<definition_category::character>(defender.name());
    givm::table board{ { .self_player = owner }, { .active_character = first }, { .active_character = enemy } };
    load_deck(board, library, { .characters = { id, id, id } }, { .characters = { id } });
    givm::executor execution;
    REQUIRE(execution.start(library, board).resume(library, board, zero_random) == execution_state::active_character_selection0);
    CHECK(character_target{ first, character_selection::prioritized }.resolve(board, owner) == third);
    CHECK(character_target{ relative_character_target{ relative_player::self, 0, character_selection::prioritized } }
        .resolve(board, owner) == third);
    const auto view = execution.view_in<execution_state::active_character_selection0>();
    CHECK(view.selection_validate(board, first) == active_character_selection_validation::defeated_character);
    CHECK(view.selection_validate(board, second) == active_character_selection_validation::valid);
    REQUIRE(view.select(library, board, zero_random, second) == execution_state::finished);
    CHECK(board[owner].state().active_character == second);
}
}
