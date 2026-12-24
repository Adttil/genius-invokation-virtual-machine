#include <concepts>
#include <cstdint>
#include <string_view>
#include <tuple>
#include <variant>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <givm/executor.hpp>

#include "../../table/test_definition_library.hpp"
#include "../test_character_source.hpp"

namespace givm_test::executor_instructions::set_health
{
namespace
{
    constexpr givm::character_id self{ givm::player_id{ 0 }, 0 }, opponent{ givm::player_id{ 1 }, 0 };

    struct plan_source
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type
        {
            givm::normal_effect plan;
            std::uint32_t value;
        };
        std::uint32_t value = 5;

        std::string_view name() const { return "HealthPlan"; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { context.add_normal_effect(givm::set_health{ .target = {}, .value = 5 }, givm::set_health{}), value };
        }
        static givm::character_state query(const definition_type&, const givm::character_initial_state&)
        {
            return { .max_health = 10, .health = 8 };
        }
        static givm::normal_effect handle(const definition_type& data, givm::round_started&,
            givm::handle_context<givm::skill_view>& context, std::uint32_t)
        {
            return context.invoke(data.plan, givm::set_health_input{ opponent, data.value });
        }
        template<class Event>
        requires (std::same_as<Event, givm::damage_preparation> || std::same_as<Event, givm::after_damage>
            || std::same_as<Event, givm::healing_preparation> || std::same_as<Event, givm::healed>)
        static givm::effect<Event::category> handle(const definition_type&, Event&,
            givm::handle_context<givm::skill_view, Event::category>&, std::uint32_t)
        {
            FAIL("setting health must not trigger damage or healing");
            return {};
        }
    };
}

TEST_CASE("setting both active characters to five bypasses damage and healing", "[set_health]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
#ifndef NDEBUG
    const auto value = GENERATE(5u, 0u);
#else
    constexpr auto value = 5u;
#endif
    const givm::test::initialized_character_source other{ "Other", { .max_health = 10, .health = 2 } };
    const auto [library, ids] = givm::test::compile_definitions_with_program(mode,
        std::tuple{ givm::start_round{}, givm::settle{}, givm::end_game{ givm::game_result::both_loss } }, std::tuple{},
        givm::test::with_passive_skill(plan_source{ value }), other);
    givm::table table{ {}, { .active_character = self }, { .active_character = opponent } };
    load_deck(table, library, { .characters = { ids.get_id<givm::definition_category::character>("HealthPlan") } },
        { .characters = { ids.get_id<givm::definition_category::character>(other.name()) } });
    givm_test::executor_driver executor;
    executor.start(library, table);
#ifndef NDEBUG
    if(value == 0)
    {
        REQUIRE_THROWS_AS(executor.advance(library, table, zero_random), givm::command_input_error);
        CHECK(table[opponent].state().health == 2);
        return;
    }
#endif
    REQUIRE(executor.advance(library, table, zero_random) == givm::execution_state::finished);
    CHECK(table[self].state().health == 5);
    CHECK(table[opponent].state().health == 5);
}

TEST_CASE("setting health respects maximum health and skips defeated and dying characters", "[set_health]")
{
    const auto owner = self.player_id();
    const auto [library, ids] = givm::test::compile_definitions_with_program(givm::compile_mode::normal,
        std::tuple{
            givm::set_health{ .target = { givm::relative_player::self, 1 }, .value = 5 },
            givm::set_health{ .target = { givm::relative_player::self, 2 }, .value = 5 },
            givm::set_health{ .target = {}, .value = 10 },
            givm::end_game{ givm::game_result::both_loss }
        }, std::tuple{},
        givm::test::initialized_character_source{ "Alive", { .max_health = 6, .health = 2 } },
        givm::test::initialized_character_source{ "Defeated", { .max_health = 10, .health = 0, .alive = false } },
        givm::test::initialized_character_source{ "Dying", { .max_health = 10, .health = 0 } });
    givm::table table{ { .self_player = owner }, { .active_character = self } };
    load_deck(table, library, { .characters = {
        ids.get_id<givm::definition_category::character>("Alive"),
        ids.get_id<givm::definition_category::character>("Defeated"),
        ids.get_id<givm::definition_category::character>("Dying") } }, {});
    givm_test::executor_driver executor;
    executor.start(library, table);
    REQUIRE(executor.advance(library, table, zero_random) == givm::execution_state::finished);
    CHECK(table[self].state().health == 6);
    CHECK(table[givm::character_id{ owner, 1 }].state().health == 0);
    CHECK_FALSE(table[givm::character_id{ owner, 1 }].state().alive);
    CHECK(table[givm::character_id{ owner, 2 }].state().health == 0);
    CHECK(table[givm::character_id{ owner, 2 }].state().alive);
}

TEST_CASE("set_health rejects dynamic root commands, invalid targets and zero", "[set_health][command_check]")
{
    using error = givm::set_health_error;
    const auto result = givm::compile(givm_test::make_source_library(), givm_test::basic_sources,
        std::tuple{ givm::set_health{}, givm::set_health{
            .target = { static_cast<givm::relative_player>(7), 0, givm::character_selection::all }, .value = 0 } },
        std::tuple{}, { .mode = givm::compile_mode::normal });
    REQUIRE_FALSE(result);
    const auto& errors = result.error();
    REQUIRE(errors.size() == 4);
    CHECK(std::get<error>(errors[0].reason).cause == error::reason::dynamic_input_in_root);
    CHECK(std::get<error>(errors[1].reason).cause == error::reason::invalid_target_player);
    CHECK(std::get<error>(errors[2].reason).cause == error::reason::invalid_target_selection);
    CHECK(std::get<error>(errors[3].reason).cause == error::reason::zero_value);
}
}
