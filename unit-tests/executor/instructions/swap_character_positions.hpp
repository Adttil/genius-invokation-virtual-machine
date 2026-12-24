#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <tuple>
#include <variant>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <givm/executor.hpp>

#include "../../table/test_definition_library.hpp"
#include "../test_character_source.hpp"

namespace givm_test::executor_instructions::swap_character_positions
{
namespace
{
    constexpr givm::player_id owner{ 0 };
    constexpr givm::character_id active{ owner, 0 }, next{ owner, 1 }, last{ owner, 2 };
    constexpr givm::character_id opponent{ givm::player_id{ 1 }, 0 };

    struct plan_source
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type
        {
            givm::normal_effect plan;
            givm::character_id second;
        };
        givm::character_id second;

        std::string_view name() const { return "PositionPlan"; }
        auto attachment_dependencies() const { return std::array<std::string_view, 1>{ "Mark" }; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            const auto mark = context.resolve_id<givm::definition_category::attachment>("Mark");
            return { context.add_normal_effect(
                givm::add_attachment{ .definition = mark, .state = { 3 }, .ignore_limit = true },
                givm::swap_character_positions{ .second = { givm::relative_player::self, 1 } },
                givm::swap_character_positions{},
                givm::set_health{ .target = { givm::relative_player::self, 1 }, .value = 5 }), second };
        }
        static givm::character_state query(const definition_type&, const givm::character_initial_state&)
        {
            return { .max_health = 10, .health = 8 };
        }
        static givm::normal_effect handle(const definition_type& data, givm::round_started&,
            givm::handle_context<givm::skill_view>& context, std::uint32_t)
        {
            return context.invoke(data.plan, givm::swap_character_positions_input{ active, data.second });
        }
        static givm::normal_effect handle(const definition_type&, givm::active_character_changed&,
            givm::handle_context<givm::skill_view>&, std::uint32_t)
        {
            FAIL("swapping positions must not switch the active character");
            return {};
        }
    };
}

TEST_CASE("position swaps preserve character and child IDs while relative targets follow the new order",
    "[swap_character_positions]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
#ifndef NDEBUG
    const auto second = GENERATE(last, active, opponent, givm::character_id{ owner, 3 });
#else
    const auto second = GENERATE(last, active);
#endif
    const auto [library, ids] = givm::test::compile_definitions_with_program(mode,
        std::tuple{ givm::start_round{}, givm::settle{}, givm::end_game{ givm::game_result::both_loss } }, std::tuple{},
        givm::test::with_passive_skill(plan_source{ second }), givm::test::initialized_character_source{ "Other" },
        givm::test::named_definition_source<givm::definition_category::attachment>{ "Mark" });
    const auto plan = ids.get_id<givm::definition_category::character>("PositionPlan");
    const auto other = ids.get_id<givm::definition_category::character>("Other");
    givm::table table{ {}, { .active_character = active }, { .active_character = opponent } };
    load_deck(table, library, { .characters = { plan, other, other } }, { .characters = { other } });
    const auto skill = table[active].skills<false>()[0].id();
    givm_test::executor_driver executor;
    executor.start(library, table);
#ifndef NDEBUG
    if(second != last && second != active)
    {
        try
        {
            executor.advance(library, table, zero_random);
            FAIL("invalid dynamic character pair was accepted");
        }
        catch(const givm::command_input_error& error)
        {
            CHECK(error.command == "swap_character_positions");
            if(second == opponent)
                CHECK(std::get<givm::invalid_entity_relation>(error.reason).cause ==
                    givm::invalid_entity_relation::reason::different_players);
            else
                CHECK(std::get<givm::invalid_entity_argument>(error.reason).cause ==
                    givm::invalid_entity_argument::reason::out_of_range);
        }
        return;
    }
#endif
    REQUIRE(executor.advance(library, table, zero_random) == givm::execution_state::finished);
    const auto characters = table[owner].characters<false>();
    CHECK(characters[0].id() == next);
    CHECK(characters[1].id() == second);
    CHECK(characters[2].id() == (second == last ? active : last));
    for(std::size_t i = 0; i != characters.size(); ++i)
        CHECK(table[characters[i].id()].state().position == i);
    CHECK(table[owner].state().active_character == active);
    CHECK(table[active].definition_id() == plan);
    CHECK(table[active].state().health == 8);
    CHECK(table[next].state().health == (second == last ? 5 : 10));
    CHECK(table[last].state().health == (second == last ? 10 : 5));
    CHECK(table[skill].character().id() == active);
    CHECK(table[skill].definition_id() == ids.get_id<givm::definition_category::skill>("PositionPlan"));
    const givm::attachment_id mark{ active, 0 };
    REQUIRE(table[active].attachments<false>().size() == 1);
    CHECK(table[mark].character().id() == active);
    CHECK(table[mark].definition_id() == ids.get_id<givm::definition_category::attachment>("Mark"));
    CHECK(table[mark].state().count == 3);
}

TEST_CASE("fixed position swaps include defeated characters and skip missing relative targets",
    "[swap_character_positions]")
{
    const auto [library, ids] = givm::test::compile_definitions_with_program(givm::compile_mode::normal,
        std::tuple{
            givm::swap_character_positions{ .second = { givm::relative_player::self, 1 } },
            givm::swap_character_positions{ { givm::relative_player::opponent }, { givm::relative_player::opponent, -1 } },
            givm::end_game{ givm::game_result::both_loss }
        }, std::tuple{}, givm::test::initialized_character_source{ "Alive" },
        givm::test::initialized_character_source{ "Defeated", { .max_health = 10, .health = 0, .alive = false } });
    const auto alive = ids.get_id<givm::definition_category::character>("Alive");
    const auto defeated = ids.get_id<givm::definition_category::character>("Defeated");
    givm::table table{ { .self_player = owner }, {}, { .active_character = opponent } };
    load_deck(table, library, { .characters = { alive, alive } }, { .characters = { alive, defeated } });
    givm_test::executor_driver executor;
    executor.start(library, table);
    REQUIRE(executor.advance(library, table, zero_random) == givm::execution_state::finished);
    CHECK(table[active].state().position == 0);
    CHECK(table[next].state().position == 1);
    CHECK(table[opponent].state().position == 1);
    CHECK(table[opponent.player_id()].characters<false>()[0].definition_id() == defeated);
}

TEST_CASE("position swaps require fixed single-character targets on the same side in root programs",
    "[swap_character_positions][command_check]")
{
    using error = givm::swap_character_positions_error;
    const auto result = givm::compile(givm_test::make_source_library(), givm_test::basic_sources,
        std::tuple{
            givm::swap_character_positions{},
            givm::swap_character_positions{ { static_cast<givm::relative_player>(7), 0, givm::character_selection::all },
                { static_cast<givm::relative_player>(8), 1, givm::character_selection::others } },
            givm::swap_character_positions{ .second = { givm::relative_player::opponent, 1 } }
        }, std::tuple{}, { .mode = givm::compile_mode::normal });
    REQUIRE_FALSE(result);
    const auto& errors = result.error();
    REQUIRE(errors.size() == 6);
    CHECK(std::get<error>(errors[0].reason).cause == error::reason::dynamic_input_in_root);
    CHECK(std::get<error>(errors[1].reason).cause == error::reason::invalid_first_player);
    CHECK(std::get<error>(errors[2].reason).cause == error::reason::invalid_first_selection);
    CHECK(std::get<error>(errors[3].reason).cause == error::reason::invalid_second_player);
    CHECK(std::get<error>(errors[4].reason).cause == error::reason::invalid_second_selection);
    CHECK(std::get<error>(errors[5].reason).cause == error::reason::different_players);
}
}
