#include <array>
#include "../test_source_library.hpp"

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <givm/executor.hpp>

#include "../table/test_definition_library.hpp"
#include "../executor/test_character_source.hpp"

namespace givm_test::definition::queries
{
constexpr std::array<std::size_t, 1> draw_positions_1{ 0 };
constexpr std::array<std::size_t, 2> draw_positions_2{ 0, 1 };

namespace
{
    struct query_counts
    {
        std::uint32_t initial_cost = 0;
        std::uint32_t target_validation = 0;
        std::uint32_t capability_checks = 0;
    };

    struct queried_card_source
    {
        static constexpr auto category = givm::definition_category::card;

        struct definition_type
        {
            query_counts* counts;
            std::uint8_t cost;
            std::size_t minimum_remaining_cards;
            bool elemental_tuning_allowed;
        };

        std::string_view source_name;
        query_counts* counts;
        std::uint8_t base_cost;
        std::size_t minimum_remaining_cards;
        bool elemental_tuning_allowed = true;

        std::string_view name() const noexcept { return source_name; }

        template<class TQuery>
        bool can_query() const noexcept
        {
            ++counts->capability_checks;
            return false;
        }

        definition_type compile(givm::definition_compile_context& context) const
        {
            const auto self = context.find_definition<givm::definition_category::card>(source_name);
            REQUIRE(self);
            CHECK(self.has_query<givm::card_initial_state>());
            CHECK(self.has_query<givm::card_target_validation>());
            return { counts, static_cast<std::uint8_t>(base_cost + 1), minimum_remaining_cards,
                elemental_tuning_allowed };
        }

        static givm::card_state query(const definition_type& definition, const givm::card_initial_state&)
        {
            ++definition.counts->initial_cost;
            return {
                .cost = { .dice_requirement = { .any = definition.cost }, .speed = givm::action_speed::fast },
                .elemental_tuning_allowed = definition.elemental_tuning_allowed
            };
        }

        static givm::target_validation query(const definition_type& definition, const givm::card_target_validation& parameters)
        {
            ++definition.counts->target_validation;
            const auto player = parameters.table[parameters.card.id().player_id()];
            return parameters.target_count() == 0 && player.deck_card_count() >= definition.minimum_remaining_cards
                ? givm::target_validation::valid_complete : givm::target_validation::invalid;
        }
    };

    struct explicitly_static_card_source : queried_card_source
    {
        static constexpr bool is_dynamic = false;
    };

    struct dynamic_card_source : queried_card_source
    {
        static constexpr bool is_dynamic = true;

        bool initial_state_enabled;
        bool target_validation_enabled;
        bool equipment_target_validation_enabled = false;

        definition_type compile(givm::definition_compile_context& context) const
        {
            const auto capability_checks = counts->capability_checks;
            const auto self = context.find_definition<givm::definition_category::card>(source_name);
            REQUIRE(self);
            CHECK(self.has_query<givm::card_initial_state>() == initial_state_enabled);
            CHECK(self.has_query<givm::card_target_validation>() == target_validation_enabled);
            CHECK(self.has_query<givm::card_equipment_target_validation>() == equipment_target_validation_enabled);
            CHECK(counts->capability_checks == capability_checks);
            return { counts, static_cast<std::uint8_t>(base_cost + 1), minimum_remaining_cards,
                elemental_tuning_allowed };
        }

        template<givm::entity_category Entity, class TEvent>
        bool can_handle() const noexcept { return false; }

        template<class TQuery>
        bool can_query() const noexcept
        {
            ++counts->capability_checks;
            if constexpr(std::is_same_v<TQuery, givm::card_initial_state>)
                return initial_state_enabled;
            else if constexpr(std::is_same_v<TQuery, givm::card_target_validation>)
                return target_validation_enabled;
            else if constexpr(std::is_same_v<TQuery, givm::card_equipment_target_validation>)
                return equipment_target_validation_enabled;
            else
                return false;
        }

        using queried_card_source::query;
        static bool query(const definition_type&, const givm::card_equipment_target_validation& parameters)
        {
            return parameters.card.player().id() == parameters.character.player().id();
        }

        template<class TView, class TEvent, class... TIndex>
        static givm::effect<TEvent::category> handle(const definition_type&, TEvent&,
            givm::handle_context<TView, TEvent::category>&, TIndex...)
        {
            FAIL("A disabled dynamic handler was invoked");
            std::unreachable();
        }
    };

    struct modifying_status_source
    {
        static constexpr auto category = givm::definition_category::card_status;

        struct definition_type
        {
            std::uint32_t* calls;
            std::uint8_t cost_per_count;
        };

        std::uint32_t* calls;
        std::uint8_t cost_per_count;

        std::string_view name() const noexcept { return "ModifyingStatus"; }

        definition_type compile(givm::definition_compile_context& context) const
        {
            const auto self = context.find_definition<givm::definition_category::card_status>("ModifyingStatus");
            REQUIRE(self);
            CHECK(self.has_query<givm::card_state_modification>());
            return { calls, cost_per_count };
        }

        static void query(const definition_type& definition, const givm::card_state_modification& parameters)
        {
            ++*definition.calls;
            parameters.state.cost.dice_requirement.any +=
                static_cast<std::uint8_t>(definition.cost_per_count * parameters.status.count);
            parameters.state.elemental_tuning_allowed = parameters.status.count == 0;
        }
    };

    struct dynamic_status_source : modifying_status_source
    {
        static constexpr bool is_dynamic = true;

        std::string_view source_name;
        bool enabled;
        std::uint32_t* capability_checks;

        std::string_view name() const noexcept { return source_name; }

        definition_type compile(givm::definition_compile_context& context) const
        {
            const auto previous_capability_checks = *capability_checks;
            const auto self = context.find_definition<givm::definition_category::card_status>(source_name);
            REQUIRE(self);
            CHECK(self.has_query<givm::card_state_modification>() == enabled);
            CHECK(*capability_checks == previous_capability_checks);
            return { calls, cost_per_count };
        }

        template<givm::entity_category Entity, class TEvent>
        bool can_handle() const noexcept { return false; }

        template<class TQuery>
        bool can_query() const noexcept
        {
            ++*capability_checks;
            return enabled;
        }

        template<class TView, class TEvent, class... TIndex>
        static givm::effect<TEvent::category> handle(const definition_type&, TEvent&,
            givm::handle_context<TView, TEvent::category>&, TIndex...)
        {
            FAIL("A disabled dynamic handler was invoked");
            std::unreachable();
        }
    };
}

TEST_CASE("empty queries cache each compiled definition and survive library copies and moves", "[definition][query]")
{
    STATIC_REQUIRE(std::is_empty_v<givm::card_initial_state>);
    STATIC_REQUIRE(std::is_empty_v<givm::character_initial_state>);
    STATIC_REQUIRE_FALSE(std::is_empty_v<givm::card_target_validation>);

    query_counts counts;
    const queried_card_source first{ "FirstQueriedCard", &counts, 1, 0 };
    const explicitly_static_card_source second{ { "SecondQueriedCard", &counts, 3, 0 } };
    auto sources = givm_test::make_source_library();
    REQUIRE(sources.add(first, second));
    CHECK(counts.initial_cost == 0);
    const auto [library, ids] = givm_test::require_success(compile(sources, givm_test::basic_sources, std::tuple{}, std::tuple{}, { .mode = givm::compile_mode::normal }));
    const auto first_id = ids.get_id<givm::definition_category::card>(first.name());
    const auto second_id = ids.get_id<givm::definition_category::card>(second.name());
    REQUIRE(counts.initial_cost == 2);
    CHECK(counts.target_validation == 0);

    CHECK(library.query(first_id, givm::card_initial_state{}).cost.dice_requirement.any == 2);
    CHECK(library[first_id].query(givm::card_initial_state{}).cost.dice_requirement.any == 2);
    CHECK(library.query(second_id, givm::card_initial_state{}).cost.dice_requirement.any == 4);

    auto copied = library;
    auto moved = std::move(copied);
    CHECK(moved[first_id].query(givm::card_initial_state{}).cost.dice_requirement.any == 2);
    CHECK(moved[second_id].query(givm::card_initial_state{}).cost.dice_requirement.any == 4);
    auto assigned = library;
    assigned = moved;
    CHECK(assigned[first_id].query(givm::card_initial_state{}).cost.dice_requirement.any == 2);
    assigned = std::move(moved);
    CHECK(assigned[second_id].query(givm::card_initial_state{}).cost.dice_requirement.any == 4);
    CHECK(counts.initial_cost == 2);
    CHECK(counts.target_validation == 0);
    CHECK(counts.capability_checks == 0);
}

TEST_CASE("dynamic card query availability is selected per source before runtime", "[definition][query]")
{
    query_counts counts;
    const dynamic_card_source initial_source{ { "CustomInitialState", &counts, 3, 10 }, true, false };
    const dynamic_card_source validation_source{ { "CustomValidation", &counts, 7, 10 }, false, true, true };
    const givm::test::initialized_character_source character;
    const auto [library, ids] = givm::test::compile_definitions_with_program(
        givm::compile_mode::normal,
        std::tuple{ givm::draw_cards{ .position = 0, .count = 2 }, givm::end_game{ givm::game_result::both_loss } },
        std::tuple{}, initial_source, validation_source, character);
    const auto initial_id = ids.get_id<givm::definition_category::card>(initial_source.name());
    const auto validation_id = ids.get_id<givm::definition_category::card>(validation_source.name());
    REQUIRE(counts.initial_cost == 1);
    REQUIRE(counts.target_validation == 0);
    REQUIRE(counts.capability_checks > 0);
    const auto capability_checks = counts.capability_checks;

    CHECK(library[initial_id].query(givm::card_initial_state{}).cost.dice_requirement.any == 4);
    CHECK(library[validation_id].query(givm::card_initial_state{}).cost.dice_requirement.any == 0);
    givm::table table{ { .self_player = givm::player_id{ 0 } } };
    load_deck(table, library, { .cards = { initial_id, validation_id },
        .characters = { ids.get_id<givm::definition_category::character>(character.name()) } }, {});
    givm_test::executor_driver executor;
    executor.start(library, table);
    auto random = []() -> std::uint32_t { return 0; };
    REQUIRE(executor.advance(library, table, random) == givm::execution_state::finished);
    REQUIRE(table[givm::player_id{ 0 }].hand_card_count() == 2);
    const auto copied = library;
    for(const auto card : table[givm::player_id{ 0 }].hand_cards())
    {
        const auto result = copied[card.definition_id()].query(
            givm::card_target_validation{ card, table, copied });
        CHECK(result == (card.definition_id() == initial_id
            ? givm::target_validation::valid_complete : givm::target_validation::invalid));
        CHECK(copied.query(card.definition_id(), givm::card_equipment_target_validation{
            card, *table[givm::player_id{ 0 }].characters().begin() }) == (card.definition_id() == validation_id));
    }
    CHECK(copied[initial_id].query(givm::card_initial_state{}).cost.dice_requirement.any == 4);
    CHECK(copied[validation_id].query(givm::card_initial_state{}).cost.dice_requirement.any == 0);
    CHECK(counts.initial_cost == 1);
    CHECK(counts.target_validation == 1);
    CHECK(counts.capability_checks == capability_checks);
}

TEST_CASE("dynamic void queries select a source implementation or the no-op default", "[definition][query]")
{
    std::uint32_t calls = 0;
    std::uint32_t capability_checks = 0;
    const dynamic_status_source enabled{ { &calls, 2 }, "EnabledStatus", true, &capability_checks };
    const dynamic_status_source disabled{ { &calls, 2 }, "DisabledStatus", false, &capability_checks };
    const auto [library, ids] = givm::test::compile_definitions(enabled, disabled);
    const auto enabled_id = ids.get_id<givm::definition_category::card_status>(enabled.name());
    const auto disabled_id = ids.get_id<givm::definition_category::card_status>(disabled.name());
    REQUIRE(capability_checks > 0);
    const auto build_capability_checks = capability_checks;
    CHECK(calls == 0);
    givm::card_state state{ .cost = { .dice_requirement = { .any = 3 } } };
    const givm::status_state status{ .count = 2 };
    library[disabled_id].query(givm::card_state_modification{ state, status });
    CHECK(state.cost.dice_requirement.any == 3);
    CHECK(state.elemental_tuning_allowed);
    library[enabled_id].query(givm::card_state_modification{ state, status });
    CHECK(state.cost.dice_requirement.any == 7);
    CHECK_FALSE(state.elemental_tuning_allowed);
    CHECK(calls == 1);
    CHECK(capability_checks == build_capability_checks);
}

TEST_CASE("card state modifications use status state and survive library copies", "[definition][query]")
{
    const givm::test::named_definition_source<givm::definition_category::card_status> default_source{ "DefaultStatus" };
    std::uint32_t calls = 0;
    const modifying_status_source modifying_source{ &calls, 2 };
    const auto [library, ids] = givm::test::compile_definitions(default_source, modifying_source);
    const auto default_id = ids.get_id<givm::definition_category::card_status>(default_source.name());
    const auto modifying_id = ids.get_id<givm::definition_category::card_status>(modifying_source.name());
    givm::card_state state{
        .cost = { .dice_requirement = { .same = 1, .any = 3 },
            .speed = givm::action_speed::combat, .energy = 2 },
        .elemental_tuning_allowed = false
    };
    const givm::status_state status{ .count = 2 };

    CHECK(calls == 0);
    library[default_id].query(givm::card_state_modification{ state, status });
    CHECK(state.cost.dice_requirement.same == 1);
    CHECK(state.cost.dice_requirement.any == 3);
    CHECK(state.cost.speed == givm::action_speed::combat);
    CHECK(state.cost.energy == 2);
    CHECK_FALSE(state.elemental_tuning_allowed);

    library[modifying_id].query(givm::card_state_modification{ state, status });
    CHECK(state.cost.dice_requirement.any == 7);
    CHECK_FALSE(state.elemental_tuning_allowed);
    CHECK(status.count == 2);

    const auto copied = library;
    const givm::status_state empty_status{ .count = 0 };
    copied[modifying_id].query(givm::card_state_modification{ state, empty_status });
    CHECK(state.cost.dice_requirement.any == 7);
    CHECK(state.elemental_tuning_allowed);
    copied[modifying_id].query(givm::card_state_modification{ state, status });
    CHECK(state.cost.dice_requirement.any == 11);
    CHECK_FALSE(state.elemental_tuning_allowed);
    CHECK(calls == 3);
}

TEST_CASE("deck loading and card insertion use cached initial card states", "[definition][query]")
{
    query_counts counts;
    const queried_card_source first{ "UntunableCard", &counts, 1, 0, false };
    const queried_card_source second{ "TunableCard", &counts, 3, 0 };
    auto sources = givm_test::make_source_library();
    REQUIRE(sources.add(first, second));
    const std::array card_names{ first.name(), second.name() };
    const givm::test::initialization_skill_source initialization{
        [](givm::definition_compile_context& context)
        {
            return std::tuple{
                givm::insert_deck_card{ .player = givm::player_id{ 0 },
                    .definition = context.resolve_id<givm::definition_category::card>("UntunableCard") },
                givm::insert_deck_card{ .player = givm::player_id{ 1 },
                    .definition = context.resolve_id<givm::definition_category::card>("TunableCard") } };
        }, card_names };
    const givm::test::initialization_character_source character;
    REQUIRE(sources.add(initialization, character));
    const auto [library, ids] = givm_test::require_success(compile(sources, givm_test::basic_sources, std::tuple{
        givm::start_battle{}, givm::settle{},
        givm::draw_cards{ .position = 0, .count = 1 },
        givm::draw_cards{ .player = givm::relative_player::opponent, .position = 0, .count = 1 },
        givm::settle{}, givm::end_game{ givm::game_result::both_loss }
    }, std::tuple{}, { .mode = givm::compile_mode::normal }));
    const auto first_id = ids.get_id<givm::definition_category::card>(first.name());
    const auto second_id = ids.get_id<givm::definition_category::card>(second.name());
    REQUIRE(counts.initial_cost == 2);

    const auto check_state = [&](const auto card)
    {
        const bool is_first = card.definition_id() == first_id;
        CHECK(card.state().cost.dice_requirement.any == (is_first ? 2 : 4));
        CHECK(card.state().cost.speed == givm::action_speed::fast);
        CHECK(card.state().elemental_tuning_allowed == not is_first);
    };
    givm::table table{ { .round_number = 1, .self_player = givm::player_id{ 0 } } };
    load_deck(table, library, { .cards = { first_id, second_id },
        .characters = { ids.get_id<givm::definition_category::character>(character.name()) } }, { .cards = { second_id, first_id } });
    for(const auto player : table.players())
    {
        REQUIRE(player.deck_card_count() == 2);
        for(const auto card : player.deck_cards()) check_state(card);
    }
    CHECK(counts.initial_cost == 2);

    givm_test::executor_driver executor;
    executor.start(library, table);
    auto random = []() -> std::uint32_t { return 0; };
    REQUIRE(executor.advance(library, table, random) == givm::execution_state::finished);
    for(const auto player : table.players())
    {
        REQUIRE(player.hand_card_count() == 1);
        REQUIRE(player.deck_card_count() == 2);
        const auto drawn = *player.hand_cards().begin();
        CHECK(drawn.definition_id() == (player.id() == givm::player_id{ 0 } ? first_id : second_id));
        check_state(drawn);
        for(const auto card : player.deck_cards()) check_state(card);
    }
    CHECK(counts.initial_cost == 2);
}

TEST_CASE("nonempty queries use current table state and compiled definition data", "[definition][query]")
{
    query_counts counts;
    const queried_card_source source{ "RemainingDeckCard", &counts, 1, 2 };
    const auto [library, ids] = givm::test::compile_definitions_with_program(
        givm::compile_mode::normal,
        std::tuple{ givm::draw_cards{ .position = 0, .count = 1 }, givm::end_game{ givm::game_result::both_loss } },
        std::tuple{}, source);
    const auto id = ids.get_id<givm::definition_category::card>(source.name());
    givm::table table{ { .self_player = givm::player_id{ 0 } } };
    load_deck(table, library, { .cards = { id, id, id } }, {});
    auto random = []() -> std::uint32_t { return 0; };
    givm_test::executor_driver first_draw;
    first_draw.start(library, table);
    REQUIRE(first_draw.advance(library, table, random) == givm::execution_state::finished);
    const auto card = (*table[givm::player_id{ 0 }].hand_cards().begin()).id();
    CHECK(counts.target_validation == 0);
    CHECK(library.query(id, givm::card_target_validation{ table[card], table, library })
        == givm::target_validation::valid_complete);
    CHECK(counts.target_validation == 1);

    givm_test::executor_driver second_draw;
    second_draw.start(library, table);
    REQUIRE(second_draw.advance(library, table, random) == givm::execution_state::finished);
    CHECK(library[id].query(givm::card_target_validation{ table[card], table, library })
        == givm::target_validation::invalid);
    CHECK(counts.target_validation == 2);
    CHECK(counts.initial_cost == 1);
}

TEST_CASE("missing queries use their operation specific defaults", "[definition][query]")
{
    const givm::test::named_definition_source<givm::definition_category::card> card_source{ "DefaultQueryCard" };
    const givm::test::named_definition_source<givm::definition_category::character> character_source{ "DefaultQueryCharacter" };
    const auto [library, ids] = givm::test::compile_definitions_with_program(
        givm::compile_mode::normal,
        std::tuple{ givm::draw_cards{ .position = 0, .count = 1 }, givm::end_game{ givm::game_result::both_loss } },
        std::tuple{}, card_source, character_source);
    const auto card_definition = ids.get_id<givm::definition_category::card>(card_source.name());
    const auto character_definition = ids.get_id<givm::definition_category::character>(character_source.name());
    const auto state = library[character_definition].query(givm::character_initial_state{});
    CHECK(state.max_health == 0);
    CHECK(state.max_energy == 0);
    CHECK(state.health == 0);
    CHECK(state.energy == 0);
    CHECK(state.aura == givm::element_aura::none);
    const auto cost = library[card_definition].query(givm::card_initial_state{}).cost;
    CHECK(cost.dice_requirement.fixed.total() == 0);
    CHECK(cost.dice_requirement.same == 0);
    CHECK(cost.dice_requirement.any == 0);
    CHECK(cost.speed == givm::action_speed::fast);

    givm::table table{ { .self_player = givm::player_id{ 0 } } };
    load_deck(table, library, { .cards = { card_definition } }, {});
    givm_test::executor_driver draw;
    draw.start(library, table);
    auto random = []() -> std::uint32_t { return 0; };
    REQUIRE(draw.advance(library, table, random) == givm::execution_state::finished);
    const auto card = *table[givm::player_id{ 0 }].hand_cards().begin();
    CHECK(library.query(card_definition, givm::card_target_validation{ card, table, library })
        == givm::target_validation::valid_complete);
    constexpr givm::character_id first{ givm::player_id{ 0 }, 0 };
    constexpr givm::character_id second{ givm::player_id{ 1 }, 0 };
    STATIC_REQUIRE(givm::action_target_count({ nullptr, second }) == 0);
    STATIC_REQUIRE(givm::action_target_count({ first }) == 1);
    STATIC_REQUIRE(givm::action_target_count({ first, second }) == 2);
    CHECK(library.query(card_definition, givm::card_target_validation{ card, table, library, { first } })
        == givm::target_validation::invalid);
    CHECK(library.query(card_definition, givm::card_target_validation{ card, table, library, { first, second } })
        == givm::target_validation::invalid);
}
}
