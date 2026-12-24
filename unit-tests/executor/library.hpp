#include "../test_source_library.hpp"

#include <cstdint>
#include <tuple>
#include <variant>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <givm/definition.hpp>
#include <givm/executor.hpp>
#include <givm/table.hpp>

namespace givm_test::executor::library
{
TEST_CASE("compile rejects invalid options before building a library", "[executor][library][compile]")
{
    using reason = givm::invalid_compile_option::reason;
    auto sources = givm_test::make_source_library();
    const auto result = givm::compile(sources, givm_test::basic_sources, std::tuple{}, std::tuple{},
        { .mode = static_cast<givm::compile_mode>(255),
          .reaction_owner = static_cast<givm::reaction_ownership>(255), .settlement = nullptr,
          .simultaneous_defeat = static_cast<givm::simultaneous_defeat_rule>(255),
          .dying = static_cast<givm::dying_order>(255) });
    REQUIRE_FALSE(result);
    std::vector<reason> causes;
    for(const auto& error : result.error())
    {
        CHECK(error.location.stage == givm::compile_stage::options);
        REQUIRE(std::holds_alternative<givm::invalid_compile_option>(error.reason));
        causes.push_back(std::get<givm::invalid_compile_option>(error.reason).cause);
        CHECK_FALSE(givm::error_string(error).empty());
    }
    CHECK(causes == std::vector{ reason::invalid_mode, reason::invalid_reaction_owner, reason::null_settlement,
        reason::invalid_simultaneous_defeat, reason::invalid_dying_order });
}

TEST_CASE("initialization and round programs accept tuple-like and range forms", "[executor][library]")
{
    const auto initialization = std::tuple{
        givm::start_round{}, givm::settle{}
    };
    const std::vector<givm::any_command> round{ givm::settle{}, givm::end_game{ givm::game_result::player_0_win } };

    auto sources = givm_test::make_source_library();
    const auto [library, id_map] = givm_test::require_success(compile(sources, givm_test::basic_sources, initialization, round, { .mode = givm::compile_mode::normal }));
    auto random = []() -> std::uint32_t { return 0; };
    givm::table table{ { .self_player = givm::player_id{ 0 } } };
    givm_test::executor_driver executor;
    executor.start(library, table);
    REQUIRE(executor.advance(library, table, random) == givm::execution_state::finished);
    CHECK(table.state().round_number == 1);
    CHECK(executor.view_in<givm::execution_state::finished>().result() == givm::game_result::player_0_win);

    const givm::definition_selection selection{};
    const auto [selected_library, selected_id_map] = givm_test::require_success(compile(sources, givm_test::basic_sources, selection, initialization, round, { .mode = givm::compile_mode::normal }));
    givm::table selected_table{ { .self_player = givm::player_id{ 0 } } };
    executor.start(selected_library, selected_table);
    REQUIRE(executor.advance(selected_library, selected_table, random) == givm::execution_state::finished);
    CHECK(selected_table.state().round_number == 1);
    CHECK(executor.view_in<givm::execution_state::finished>().result() == givm::game_result::player_0_win);
}
}
