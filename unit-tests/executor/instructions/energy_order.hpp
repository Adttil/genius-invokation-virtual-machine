#include <array>
#include <cstdint>
#include <string_view>
#include <tuple>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <givm/givm.hpp>

#include "../../table/test_definition_library.hpp"
#include "../test_character_source.hpp"

namespace givm_test::executor_instructions::energy_order
{
namespace
{
    constexpr givm::player_id owner{ 0 };
    constexpr givm::character_id active{ owner, 0 };
    constexpr givm::character_id second{ owner, 1 };
    constexpr givm::character_id third{ owner, 2 };
    constexpr givm::character_id fourth{ owner, 3 };
    constexpr auto self = givm::relative_player::self;

    struct observer
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type
        {
            std::vector<givm::character_id>* targets;
            givm::immediate_effect rearrange;
        };
        std::vector<givm::character_id>* targets;
        bool insert;

        std::string_view name() const { return "Observer"; }
        auto character_dependencies() const { return std::array{ std::string_view{ "Standby" } }; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            if(insert)
                return { targets, context.add_immediate_effect(givm::enter_character{ .player = owner,
                    .definition = context.resolve_id<givm::definition_category::character>("Standby"), .position = 1 }) };
            return { targets, context.add_immediate_effect(givm::swap_character_positions{
                .first = { self, 2 }, .second = { self, 1 } }) };
        }
        static givm::character_state query(const definition_type&, const givm::character_initial_state&)
        {
            return { .max_health = 10, .max_energy = 3, .health = 10 };
        }
        static givm::immediate_effect handle(const definition_type& data, givm::changing_energy& event,
            givm::immediate_handle_context<givm::skill_view>& context, std::uint32_t)
        {
            data.targets->push_back(event.target);
            if(data.targets->size() == 1) return context.invoke(data.rearrange);
            return {};
        }
    };

    struct notification_observer
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type { std::vector<givm::character_id>* targets; };
        std::vector<givm::character_id>* targets;

        std::string_view name() const { return "NotificationObserver"; }
        definition_type compile(givm::definition_compile_context&) const { return { targets }; }
        static givm::character_state query(const definition_type&, const givm::character_initial_state&)
        {
            return { .max_health = 10, .max_energy = 3, .health = 10 };
        }
        static givm::normal_effect handle(const definition_type& data, givm::energy_changed& event,
            givm::handle_context<givm::skill_view>&, std::uint32_t)
        {
            data.targets->push_back(event.target);
            return {};
        }
    };

    void check_energy(givm::compile_mode mode, givm::character_selection selection,
        const auto& actor, auto check_order)
    {
        const givm::test::initialized_character_source standby{ "Standby" };
        const auto [library, ids] = givm::test::compile_definitions_with_program(mode,
            std::tuple{ givm::swap_character_positions{ .first = { self, 0 }, .second = { self, 2 } },
                givm::modify_energy{ .target = { self, 0, selection }, .delta = 1 },
                givm::settle{}, givm::end_game{ givm::game_result::both_loss } },
            std::tuple{}, actor, standby);
        const auto actor_id = ids.template get_id<givm::definition_category::character>(actor.name());
        const auto standby_id = ids.template get_id<givm::definition_category::character>(standby.name());
        givm::table table{ { .self_player = owner }, { .active_character = active } };
        load_deck(table, library, { .characters = { actor_id, standby_id, standby_id, standby_id } }, {});
        givm_test::executor_driver executor;
        executor.start(library, table);
        auto random = [] { return std::uint32_t{ 0 }; };
        REQUIRE(executor.advance(library, table, random) == givm::execution_state::finished);
        CHECK(table[active].state().energy == (selection == givm::character_selection::all ? 1 : 0));
        for(const auto id : { second, third, fourth }) CHECK(table[id].state().energy == 1);
        check_order(table);
    }
}

TEST_CASE("modify_energy excludes the moved anchor without energy subscribers", "[modify_energy]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    check_energy(mode, givm::character_selection::others, givm::test::initialized_character_source{},
        [](const givm::table& table) { CHECK(table[active].state().position == 2); });
}

TEST_CASE("modify_energy notifies in cyclic order from an offset anchor without adjustments", "[modify_energy]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    std::vector<givm::character_id> targets;
    const auto actor = givm::test::with_passive_skill(notification_observer{ &targets });
    const givm::test::initialized_character_source standby{ "Standby" };
    const auto [library, ids] = givm::test::compile_definitions_with_program(mode,
        std::tuple{ givm::modify_energy{ .target = { self, -1, givm::character_selection::others }, .delta = 1 },
            givm::settle{}, givm::end_game{ givm::game_result::both_loss } },
        std::tuple{}, actor, standby);
    const auto actor_id = ids.get_id<givm::definition_category::character>(actor.name());
    const auto standby_id = ids.get_id<givm::definition_category::character>(standby.name());
    givm::table table{ { .self_player = owner }, { .active_character = third } };
    load_deck(table, library, { .characters = { actor_id, standby_id, standby_id, standby_id } }, {});
    givm_test::executor_driver executor;
    executor.start(library, table);
    REQUIRE(executor.advance(library, table, zero_random) == givm::execution_state::finished);
    CHECK(targets == std::vector{ third, fourth, active });
    CHECK(table[second].state().energy == 0);
}

TEST_CASE("modify_energy keeps the original lineup order across changing_energy responses", "[modify_energy]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    const auto selection = GENERATE(givm::character_selection::others, givm::character_selection::all);
    const auto insert = GENERATE(false, true);
    std::vector<givm::character_id> targets;
    check_energy(mode, selection, givm::test::with_passive_skill(observer{ &targets, insert }),
        [&](const givm::table& table)
        {
            if(insert)
            {
                const auto characters = table[owner].characters<false>();
                REQUIRE(characters.size() == 5);
                CHECK(characters[1].state().energy == 0);
            }
            else CHECK(table[third].state().position == 3);
        });
    if(selection == givm::character_selection::others)
        CHECK(targets == std::vector{ fourth, third, second });
    else CHECK(targets == std::vector{ active, fourth, third, second });
}
}
