#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <string_view>
#include <tuple>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <givm/executor.hpp>

#include "../../table/test_definition_library.hpp"

namespace givm_test::executor_instructions::heal
{
namespace
{
    constexpr givm::character_id patient{ givm::player_id{ 0 }, 0 };
    constexpr givm::character_id other{ givm::player_id{ 0 }, 1 };

    struct healing_log
    {
        std::uint32_t initial_health = 4;
        std::uint32_t value = 2;
        std::uint32_t bonus = 0;
        bool dynamic = false;
        bool pause = false;
        bool relative_input = false;
        std::int32_t target_offset = 0;
        givm::character_selection selection = givm::character_selection::character;
        givm::healing_kind kind = givm::healing_kind::normal;
        bool cancel_patient = false;
        std::vector<givm::character_id> prepared;
        std::vector<std::uint32_t> requested;
        std::vector<std::uint32_t> actual;
        std::vector<givm::character_id> healing_targets;
        std::vector<givm::character_id> healed_targets;
        std::vector<std::array<std::uint32_t, 2>> healed_snapshots;
    };

    struct healing_source
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type
        {
            healing_log* log;
            givm::normal_effect heal;
            givm::normal_effect pause;
            givm::immediate_effect immediate_pause;
        };
        healing_log* log;
        std::string_view name() const { return "HealingSource"; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            const auto command = log->dynamic ? givm::heal{} : givm::heal{
                .source = givm::relative_character_target{ givm::relative_player::self, 0 },
                .target = givm::relative_character_target{ givm::relative_player::self,
                    log->target_offset, log->selection },
                .value = log->value, .kind = log->kind };
            return { log, context.add_normal_effect(std::tuple{ command }), log->pause
                ? context.add_normal_effect(std::tuple{ givm::replace_cards{ givm::player_id{ 0 } } }) : givm::normal_effect{}, log->pause
                ? context.add_immediate_effect(std::tuple{ givm::replace_cards{ givm::player_id{ 0 } } }) : givm::immediate_effect{} };
        }
        static givm::character_state query(const definition_type& data, const givm::character_initial_state&)
        {
            return { .max_health = 10, .health = data.log->initial_health };
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::round_started&, givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            if(data.log->dynamic)
            {
                if(data.log->relative_input)
                    return context.invoke(data.heal, givm::heal_input{ std::array{ givm::heal_input::item{ patient,
                        givm::relative_character_target{ givm::relative_player::self,
                            data.log->target_offset, data.log->selection }, data.log->value, data.log->kind } } });
                return context.invoke(data.heal, givm::heal_input{ std::array{
                    givm::heal_input::item{ patient, patient, data.log->value, data.log->kind } } });
            }
            return context.invoke(data.heal);
        }
        static givm::immediate_effect handle(const definition_type& data,
            givm::healing_preparation& event, givm::handle_context<givm::skill_view, givm::event_category::immediate>& context, std::uint32_t = 0)
        {
            CHECK(event.source.template get<givm::entity_category::character>() == patient);
            CHECK(event.kind == data.log->kind);
            CHECK(event.expected_value == data.log->value);
            CHECK_FALSE(event.cancelled);
            data.log->prepared.push_back(event.target);
            if(event.target != patient || not data.log->cancel_patient) return {};
            event.cancelled = true;
            return data.immediate_pause ? context.invoke(data.immediate_pause) : givm::immediate_effect{};
        }
        static givm::immediate_effect handle(const definition_type& data,
            givm::healing& event, givm::handle_context<givm::skill_view, givm::event_category::immediate>& context, std::uint32_t = 0)
        {
            CHECK(event.kind == data.log->kind);
            CHECK(event.source.template get<givm::entity_category::character>() == patient);
            data.log->requested.push_back(event.value);
            data.log->healing_targets.push_back(event.target);
            event.value += data.log->bonus;
            return data.immediate_pause ? context.invoke(data.immediate_pause) : givm::immediate_effect{};
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::healed& event, givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            CHECK(event.kind == data.log->kind);
            CHECK(event.expected_value == data.log->value + data.log->bonus);
            CHECK(event.source.template get<givm::entity_category::character>() == patient);
            data.log->actual.push_back(event.value);
            data.log->healed_targets.push_back(event.target);
            data.log->healed_snapshots.push_back({ context.table()[patient].state().health,
                context.table()[other].state().health });
            return data.pause ? context.invoke(data.pause) : givm::normal_effect{};
        }
    };

    struct bare_character_source
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type { std::uint32_t initial_health; };
        std::uint32_t initial_health;
        std::string_view name() const { return "BareCharacter"; }
        definition_type compile(givm::definition_compile_context&) const { return { initial_health }; }
        static givm::character_state query(const definition_type& data, const givm::character_initial_state&)
        {
            return { .max_health = 10, .health = data.initial_health };
        }
    };

    auto compile_healing(healing_log& log, givm::compile_mode mode, std::uint32_t other_health = 4)
    {
        return givm::test::compile_definitions_with_program(mode,
            std::tuple{ givm::start_round{}, givm::settle{}, givm::end_game{ givm::game_result::both_loss } }, std::tuple{},
            givm::test::with_passive_skill(healing_source{ &log }), bare_character_source{ other_health });
    }

    void load_healing(givm::table& table, const givm::definition_library& library, const givm::issued_id_map& ids)
    {
        load_deck(table, library, { .characters = { ids.get_id<givm::definition_category::character>("HealingSource"),
            ids.get_id<givm::definition_category::character>("BareCharacter") } }, {});
    }
}

TEST_CASE("range healing applies every target before healed notifications", "[heal][group]")
{
    healing_log log{ .initial_health = GENERATE(4u, 10u), .value = 2, .bonus = 1,
        .dynamic = GENERATE(false, true), .relative_input = true,
        .target_offset = GENERATE(0, 1, -1),
        .selection = GENERATE(givm::character_selection::all, givm::character_selection::others) };
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    const auto [library, ids] = compile_healing(log, mode);
    givm::table table{ { .self_player = givm::player_id{ 0 } },
        { .active_character = patient } };
    load_healing(table, library, ids);
    givm_test::executor_driver executor;
    executor.start(library, table);
    auto random = [] { return std::uint32_t{ 0 }; };
    REQUIRE(executor.advance(library, table, random) == givm::execution_state::finished);
    const auto anchor = log.target_offset == 0 ? patient : other;
    const auto remaining = anchor == patient ? other : patient;
    const auto expected_targets = log.selection == givm::character_selection::all
        ? std::vector{ anchor, remaining } : std::vector{ remaining };
    const std::array<std::uint32_t, 2> expected_health{
        std::ranges::any_of(expected_targets, [](auto id) { return id == patient; })
            ? std::min(log.initial_health + 3u, 10u) : log.initial_health,
        std::ranges::any_of(expected_targets, [](auto id) { return id == other; }) ? 7u : 4u };
    std::vector<std::uint32_t> expected_recovery;
    for(const auto target : expected_targets)
        expected_recovery.push_back(target == patient ? std::min(3u, 10u - log.initial_health) : 3u);
    CHECK(table[patient].state().health == expected_health[0]);
    CHECK(table[other].state().health == expected_health[1]);
    CHECK(log.requested == std::vector<std::uint32_t>(expected_targets.size(), 2u));
    CHECK(log.actual == expected_recovery);
    CHECK(log.prepared == expected_targets);
    CHECK(log.healing_targets == expected_targets);
    CHECK(log.healed_targets == expected_targets);
    CHECK(log.healed_snapshots == std::vector<std::array<std::uint32_t, 2>>(expected_targets.size(), expected_health));
}

TEST_CASE("healing modifies the request then reports actual recovery including zero", "[heal]")
{
    healing_log log;
    log.dynamic = GENERATE(false, true);
    if(log.dynamic) log.relative_input = GENERATE(false, true);
    log.initial_health = GENERATE(0u, 5u, 10u);
    log.value = GENERATE(0u, 2u, std::numeric_limits<std::uint32_t>::max() - 3);
    log.bonus = GENERATE(0u, 3u);
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    const auto [library, ids] = compile_healing(log, mode);
    givm::table table{ { .self_player = givm::player_id{ 0 } },
        { .active_character = givm::character_id{ givm::player_id{ 0 }, 0 } } };
    load_healing(table, library, ids);
    givm_test::executor_driver executor;
    executor.start(library, table);
    auto random = [] { return std::uint32_t{ 0 }; };
    REQUIRE(executor.advance(library, table, random) == givm::execution_state::finished);
    const auto actual = log.initial_health == 0 ? 0u : std::min(log.value + log.bonus, 10 - log.initial_health);
    CHECK(table[patient].state().health == log.initial_health + actual);
    CHECK(log.prepared == (log.initial_health == 0 ? decltype(log.prepared){} : std::vector{ patient }));
    CHECK(log.requested == (log.initial_health == 0 ? decltype(log.requested){} : std::vector{ log.value }));
    CHECK(log.actual == (log.initial_health == 0 ? decltype(log.actual){} : std::vector{ actual }));
    CHECK(log.healing_targets == (log.initial_health == 0 ? decltype(log.healing_targets){} : std::vector{ patient }));
    CHECK(log.healed_targets == (log.initial_health == 0 ? decltype(log.healed_targets){} : std::vector{ patient }));
}

TEST_CASE("cancelling distribution skips modification and notification for only that target", "[heal][group]")
{
    healing_log log{ .value = 2, .bonus = 1, .dynamic = GENERATE(false, true), .relative_input = true,
        .selection = givm::character_selection::all, .kind = givm::healing_kind::distribution, .cancel_patient = true };
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    const auto [library, ids] = compile_healing(log, mode);
    givm::table table{ { .self_player = givm::player_id{ 0 } }, { .active_character = patient } };
    load_healing(table, library, ids);
    givm_test::executor_driver executor;
    executor.start(library, table);
    auto random = [] { return std::uint32_t{ 0 }; };
    REQUIRE(executor.advance(library, table, random) == givm::execution_state::finished);
    CHECK(log.prepared == std::vector{ patient, other });
    CHECK(log.healing_targets == std::vector{ other });
    CHECK(log.healed_targets == std::vector{ other });
    CHECK(log.actual == std::vector{ 3u });
    CHECK(table[patient].state().health == 4);
    CHECK(table[other].state().health == 7);
}

TEST_CASE("cancelled healing resumes without modification or notification", "[heal][resume]")
{
    healing_log log{ .dynamic = GENERATE(false, true), .pause = true, .cancel_patient = true };
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    const auto [library, ids] = compile_healing(log, mode);
    givm::table table{ { .self_player = givm::player_id{ 0 } }, { .active_character = patient } };
    load_healing(table, library, ids);
    givm_test::executor_driver executor;
    executor.start(library, table);
    auto random = [] { return std::uint32_t{ 0 }; };
    REQUIRE(givm_test::is_card_selection(executor.advance(library, table, random)));
    executor.submitted(executor.view_in<givm::execution_state::card_selection0>().select(library, table, random, {}));
    REQUIRE(executor.advance(library, table, random) == givm::execution_state::finished);
    CHECK(log.prepared == std::vector{ patient });
    CHECK(log.requested.empty());
    CHECK(log.actual.empty());
    CHECK(table[patient].state().health == 4);
}

TEST_CASE("range healing excludes defeated characters and permits an empty range", "[heal][group]")
{
    healing_log log{ .value = 2, .bonus = 1, .dynamic = GENERATE(false, true), .relative_input = true,
        .selection = GENERATE(givm::character_selection::all, givm::character_selection::others) };
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    const auto [library, ids] = compile_healing(log, mode, 0);
    givm::table table{ { .self_player = givm::player_id{ 0 } }, { .active_character = patient } };
    load_healing(table, library, ids);
    givm_test::executor_driver executor;
    executor.start(library, table);
    auto random = [] { return std::uint32_t{ 0 }; };
    REQUIRE(executor.advance(library, table, random) == givm::execution_state::finished);
    CHECK(table[other].state().health == 0);
    if(log.selection == givm::character_selection::all)
    {
        CHECK(table[patient].state().health == 7);
        CHECK(log.requested == std::vector{ 2u });
        CHECK(log.actual == std::vector{ 3u });
        CHECK(log.healing_targets == (log.initial_health == 0 ? decltype(log.healing_targets){} : std::vector{ patient }));
        CHECK(log.healed_targets == (log.initial_health == 0 ? decltype(log.healed_targets){} : std::vector{ patient }));
        CHECK(log.healed_snapshots == std::vector<std::array<std::uint32_t, 2>>{ { 7, 0 } });
    }
    else
    {
        CHECK(table[patient].state().health == 4);
        CHECK(log.requested.empty());
        CHECK(log.actual.empty());
        CHECK(log.healing_targets.empty());
        CHECK(log.healed_targets.empty());
    }
}

TEST_CASE("healing broadcasts resume and copy before and after recovery", "[heal][resume]")
{
    healing_log log{ .value = 5, .bonus = 1, .dynamic = GENERATE(false, true), .pause = true };
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    const auto [library, ids] = compile_healing(log, mode);
    givm::table table{ { .self_player = givm::player_id{ 0 } },
        { .active_character = givm::character_id{ givm::player_id{ 0 }, 0 } } };
    load_healing(table, library, ids);
    givm_test::executor_driver executor;
    executor.start(library, table);
    auto random = [] { return std::uint32_t{ 0 }; };
    REQUIRE(givm_test::is_card_selection(executor.advance(library, table, random)));
    CHECK(table[patient].state().health == 4);
    CHECK(log.requested == std::vector{ 5u });
    CHECK(log.actual.empty());
    auto before_executor = executor;
    auto before_table = table;
    for(auto [running, current] : { std::pair{ &executor, &table }, std::pair{ &before_executor, &before_table } })
    {
        running->submitted(running->view_in<givm::execution_state::card_selection0>().select(library, *current, random, {}));
        REQUIRE(givm_test::is_card_selection(running->advance(library, *current, random)));
        CHECK((*current)[patient].state().health == 10);
        auto after_executor = *running;
        auto after_table = *current;
        for(auto [finishing, final] : { std::pair{ running, current }, std::pair{ &after_executor, &after_table } })
        {
            finishing->submitted(finishing->view_in<givm::execution_state::card_selection0>().select(library, *final, random, {}));
            REQUIRE(finishing->advance(library, *final, random) == givm::execution_state::finished);
            CHECK((*final)[patient].state().health == 10);
        }
    }
    CHECK(log.requested == std::vector{ 5u });
    CHECK(log.actual == std::vector{ 6u, 6u });
}

TEST_CASE("range healing resumes and copies during calculations and notifications", "[heal][group][resume]")
{
    healing_log log{ .value = 2, .bonus = 1, .dynamic = GENERATE(false, true),
        .pause = true, .relative_input = true, .selection = givm::character_selection::all };
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    const auto [library, ids] = compile_healing(log, mode);
    givm::table table{ { .self_player = givm::player_id{ 0 } }, { .active_character = patient } };
    load_healing(table, library, ids);
    givm_test::executor_driver executor;
    executor.start(library, table);
    auto random = [] { return std::uint32_t{ 0 }; };

    REQUIRE(givm_test::is_card_selection(executor.advance(library, table, random)));
    CHECK(table[patient].state().health == 4);
    CHECK(table[other].state().health == 4);
    executor.submitted(executor.with_view<givm::execution_state::card_selection0, givm::execution_state::card_selection1>([&](auto view) -> decltype(auto) { return view.select(library, table, random, {}); }));
    REQUIRE(givm_test::is_card_selection(executor.advance(library, table, random)));
    CHECK(table[patient].state().health == 7);
    CHECK(table[other].state().health == 4);
    CHECK(log.requested == std::vector{ 2u, 2u });
    CHECK(log.actual.empty());
    auto before_executor = executor;
    auto before_table = table;
    for(auto [running, current] : { std::pair{ &executor, &table }, std::pair{ &before_executor, &before_table } })
    {
        running->submitted(running->view_in<givm::execution_state::card_selection0>().select(library, *current, random, {}));
        REQUIRE(givm_test::is_card_selection(running->advance(library, *current, random)));
        CHECK((*current)[patient].state().health == 7);
        CHECK((*current)[other].state().health == 7);
        auto after_executor = *running;
        auto after_table = *current;
        for(auto [finishing, final] : { std::pair{ running, current }, std::pair{ &after_executor, &after_table } })
        {
            finishing->submitted(finishing->view_in<givm::execution_state::card_selection0>().select(library, *final, random, {}));
            REQUIRE(givm_test::is_card_selection(finishing->advance(library, *final, random)));
            finishing->submitted(finishing->view_in<givm::execution_state::card_selection0>().select(library, *final, random, {}));
            REQUIRE(finishing->advance(library, *final, random) == givm::execution_state::finished);
            CHECK((*final)[patient].state().health == 7);
            CHECK((*final)[other].state().health == 7);
        }
    }
    CHECK(log.healing_targets == std::vector{ patient, other });
    CHECK(log.healed_targets == std::vector{ patient, other, other, patient, other, other });
    CHECK(log.actual == std::vector<std::uint32_t>(6, 3u));
    CHECK(log.healed_snapshots == std::vector<std::array<std::uint32_t, 2>>(6, { 7, 7 }));
}
}
