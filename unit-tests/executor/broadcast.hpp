#include <cstddef>
#include "../test_source_library.hpp"

#include <array>
#include <concepts>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <givm/givm.hpp>

#include "../table/test_definition_library.hpp"

namespace givm_test::executor::broadcast
{
constexpr std::array<std::size_t, 1> draw_positions_1{ 0 };
constexpr std::array<std::size_t, 2> draw_positions_2{ 0, 1 };

namespace
{
    struct character_source
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type { givm::optional_definition_id<givm::definition_category::skill> skill; };
        std::string_view source_name;
        std::string_view skill_name;

        std::string_view name() const { return source_name; }
        auto skill_dependencies() const { return std::array{ skill_name }; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { context.resolve_id<givm::definition_category::skill>(skill_name) };
        }
        static givm::optional_definition_id<givm::definition_category::skill> query(const definition_type& data, const givm::character_initial_skill& input)
        {
            return input.skill_index == 0 ? data.skill : givm::optional_definition_id<givm::definition_category::skill>{};
        }
        static givm::character_state query(const definition_type&, const givm::character_initial_state&)
        {
            return { .max_health = 10, .health = 10 };
        }
        static givm::normal_effect handle(const definition_type&, givm::before_action&, givm::handle_context<givm::skill_view>&, std::uint32_t = 0)
        {
            FAIL_CHECK("Global broadcasts do not dispatch to the character definition itself");
            return {};
        }
    };

    struct response_source
    {
        static constexpr auto category = givm::definition_category::skill;
        struct definition_type
        {
            std::vector<givm::character_id>* handlers;
            givm::normal_effect entry;
            bool terminal;
        };
        std::string_view source_name;
        std::vector<givm::character_id>* handlers;
        bool terminal;
        std::string_view name() const noexcept { return source_name; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            if(terminal)
                return { handlers, context.add_normal_effect(std::tuple{
                    givm::settle{}, givm::end_game{ .result = givm::game_result::player_1_win }
                }), true };
            return { handlers, context.add_normal_effect(std::tuple{
                givm::apply_element{}
            }), false };
        }
        static givm::normal_effect handle(
            const definition_type& data, givm::round_started&,
            givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            const auto self = context.entity();
            if(not data.handlers->empty())
                CHECK(context.table()[givm::character_id{ givm::player_id{ 0 }, 0 }].state().aura == givm::element_aura::hydro);
            data.handlers->push_back(self.character().id());
            if(data.terminal) return context.invoke(data.entry);
            return context.invoke(data.entry, givm::apply_element_input{
                .source = self.id(), .target = { givm::player_id{ 0 }, 0 }, .element = givm::element::hydro });
        }
    };
    struct nested_selection_source
    {
        static constexpr auto category = givm::definition_category::skill;
        struct definition_type
        {
            std::vector<givm::hand_card_id>* drawn;
            givm::normal_effect draw_entry;
            givm::normal_effect selection_entry;
        };
        std::vector<givm::hand_card_id>* drawn;

        std::string_view name() const noexcept { return "NestedSelection"; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return {
                drawn,
                context.add_normal_effect(std::tuple{ givm::draw_cards{ .position = 0, .count = 2 } }),
                context.add_normal_effect(std::tuple{
                    givm::replace_cards{ .player = givm::player_id{ 0 } },
                    givm::replace_cards{ .player = givm::player_id{ 0 } }
                })
            };
        }

        static givm::normal_effect handle(
            const definition_type& data, givm::round_started&,
            givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            return context.invoke(data.draw_entry);
        }

        static givm::normal_effect handle(
            const definition_type& data, givm::card_drawn& event,
            givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            data.drawn->push_back(event.card);
            return context.invoke(data.selection_entry);
        }
    };
    struct context_source
    {
        static constexpr auto category = givm::definition_category::skill;
        struct definition_type
        {
            std::vector<std::uint32_t>* samples;
            givm::normal_effect entry;
        };
        std::vector<std::uint32_t>* samples;

        std::string_view name() const noexcept { return "HandleContext"; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { samples, context.add_normal_effect(std::tuple{ givm::draw_cards{ .position = 0, .count = 1 } }) };
        }
        static givm::normal_effect handle(const definition_type& data,
                           givm::round_started&, givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            const auto self = context.entity();
            CHECK(context.table()[self.player().id()].deck_card_count() == 1);
            data.samples->push_back(context.random());
            data.samples->push_back(context.random());
            return context.invoke(data.entry);
        }
    };

    struct mixed_response_source
    {
        static constexpr auto category = givm::definition_category::skill;
        struct definition_type
        {
            std::vector<givm::character_id>* handlers;
            std::uint32_t* nested_responses;
            givm::normal_effect empty;
            givm::normal_effect change_active;
            givm::normal_effect draw;
        };
        std::vector<givm::character_id>* handlers;
        std::uint32_t* nested_responses;

        std::string_view name() const noexcept { return "MixedResponses"; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { handlers, nested_responses,
                context.add_normal_effect(std::tuple{}),
                context.add_normal_effect(std::tuple{ givm::set_active_character{} }),
                context.add_normal_effect(std::tuple{ givm::draw_cards{ .position = 0, .count = 1 } }) };
        }
        static givm::normal_effect handle(const definition_type& data,
                                          givm::round_started&, givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            const auto self = context.entity();
            data.handlers->push_back(self.character().id());
            switch(self.character().id().index())
            {
            case 0: return {};
            case 1: return context.invoke(data.empty);
            case 2: return context.invoke(data.change_active, givm::set_active_character_input{ .current = self.character().id() });
            default: return context.invoke(data.draw);
            }
        }
        static givm::normal_effect handle(const definition_type& data,
                                          givm::card_drawn&, givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            ++*data.nested_responses;
            return context.invoke(data.empty);
        }
    };

    template<class TView>
    struct order_source
    {
        static constexpr auto category = givm::definition_category_of<std::remove_cvref_t<TView>::category>;
        struct definition_type
        {
            std::vector<std::string>* log;
            std::string_view name;
        };
        std::vector<std::string>* log;
        std::string_view source_name;
        std::vector<std::string_view> source_tags{};

        std::string_view name() const { return source_name; }
        const auto& tags() const { return source_tags; }
        definition_type compile(givm::definition_compile_context&) const { return { log, source_name }; }
        static givm::normal_effect handle(const definition_type& data, givm::before_action&, givm::handle_context<TView>& context, std::uint32_t = 0)
        {
            const auto self = context.entity();
            std::string label = std::to_string(self.player().id().index()) + ":" + std::string{ data.name };
            if constexpr(requires { self.character(); }) label += ":" + std::to_string(self.character().id().index());
            data.log->push_back(std::move(label));
            return {};
        }
    };

    struct order_card_source
    {
        static constexpr auto category = givm::definition_category::card;
        struct definition_type
        {
            std::vector<std::string>* log;
            givm::normal_effect prepare;
        };
        std::vector<std::string>* log;

        std::string_view name() const { return "OrderCard"; }
        auto attachment_dependencies() const
        {
            return std::array<std::string_view, 6>{ "OrdinaryA", "OrdinaryB", "Weapon", "Artifact", "Talent", "Technique" };
        }
        auto summon_dependencies() const { return std::array{ std::string_view{ "Summon" } }; }
        auto combat_status_dependencies() const { return std::array{ std::string_view{ "CombatStatus" } }; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            const auto attachments = [&](givm::relative_player player)
            {
                const auto add = [&](std::string_view name)
                {
                    return givm::add_attachment{ .player = player,
                        .definition = context.resolve_id<givm::definition_category::attachment>(name), .state = { 1 } };
                };
                return std::tuple{ add("OrdinaryA"), add("Talent"), add("Weapon"), add("Technique"), add("OrdinaryB"), add("Artifact") };
            };
            return { log, context.add_normal_effect(std::tuple_cat(
                attachments(givm::relative_player::self), attachments(givm::relative_player::opponent),
                std::tuple{
                    givm::add_combat_status{ .definition = context.resolve_id<givm::definition_category::combat_status>("CombatStatus"), .state = { 1 } },
                    givm::add_combat_status{ .player = givm::relative_player::opponent,
                        .definition = context.resolve_id<givm::definition_category::combat_status>("CombatStatus"), .state = { 1 } },
                    givm::add_summon{ .definition = context.resolve_id<givm::definition_category::summon>("Summon"), .state = { 1, 1 } },
                    givm::add_summon{ .player = givm::relative_player::opponent,
                        .definition = context.resolve_id<givm::definition_category::summon>("Summon"), .state = { 1, 1 } }
                }
            )) };
        }
        static givm::normal_effect handle(const definition_type& data, givm::round_started&, givm::handle_context<givm::deck_card_view>& context, std::uint32_t = 0)
        {
            const auto self = context.entity();
            return self.id() == givm::deck_card_id{ givm::player_id{ 0 }, 0 } ? context.invoke(data.prepare) : givm::normal_effect{};
        }
        template<class TCard>
        static givm::normal_effect handle(const definition_type& data, givm::before_action&, givm::handle_context<TCard>& context, std::uint32_t = 0)
        {
            const auto self = context.entity();
            const auto zone = std::same_as<TCard, givm::hand_card_view> ? ":hand:" : ":deck:";
            data.log->push_back(std::to_string(self.player().id().index()) + zone + std::to_string(self.id().index()));
            return {};
        }
    };

    struct zero_random { std::uint32_t operator()() const noexcept { return 0; } };
}

TEST_CASE("handle context exposes the current table random source and invocation", "[broadcast][handle-context]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    std::vector<std::uint32_t> samples;
    const context_source source{ &samples };
    const character_source character{ "ContextCharacter", source.name() };
    const givm::test::named_definition_source<givm::definition_category::card> card{ "ContextCard" };
    const auto [library, ids] = givm::test::compile_definitions_with_program(mode,
        std::tuple{ givm::start_round{}, givm::settle{}, givm::end_game{ givm::game_result::both_loss } }, std::tuple{}, source, character, card);
    givm::table table{ { .self_player = givm::player_id{ 0 } } };
    load_deck(table, library, {
        .cards = { ids.get_id<givm::definition_category::card>(card.name()) },
        .characters = { ids.get_id<givm::definition_category::character>(character.name()) }
    }, {});
    struct sequential_random
    {
        std::uint32_t next = 17;
        std::uint32_t operator()() noexcept { return next++; }
    } random;
    givm_test::executor_driver execution;
    execution.start(library, table);
    REQUIRE(execution.advance(library, table, random) == givm::execution_state::finished);
    CHECK(samples == std::vector<std::uint32_t>{ 17, 18 });
    CHECK(random.next == 19);
    CHECK(table[givm::player_id{ 0 }].hand_card_count() == 1);
    CHECK(table[givm::player_id{ 0 }].deck_card_count() == 0);
}

TEST_CASE("broadcast responses finish before the next handler and may end the game", "[broadcast]")
{
    const bool observed = GENERATE(false, true);
    const bool terminal = GENERATE(false, true);
    std::vector<givm::character_id> handlers;
    const response_source first{ "First", &handlers, terminal };
    const response_source second{ "Second", &handlers, false };
    const character_source first_character{ "FirstCharacter", first.name() };
    const character_source second_character{ "SecondCharacter", second.name() };
    auto sources = givm_test::make_source_library();
    REQUIRE(sources.add(first, second, first_character, second_character));
    const auto [library, ids] = givm_test::require_success(compile(sources, givm_test::basic_sources,
        std::tuple{ givm::start_round{}, givm::settle{}, givm::end_game{ .result = givm::game_result::both_loss } }, std::tuple{}, { .mode = observed ? givm::compile_mode::observed : givm::compile_mode::normal }
    ));
    givm::table table{ { .self_player = givm::player_id{ 0 } } };
    load_deck(table, library, { .characters = {
        ids.get_id<givm::definition_category::character>(first_character.name()), ids.get_id<givm::definition_category::character>(second_character.name())
    } }, {});
    givm_test::executor_driver target;
    target.start(library, table);
    zero_random random;
    REQUIRE(target.advance(library, table, random)
        == givm::execution_state::finished);
    if(terminal)
    {
        CHECK(handlers == std::vector{ givm::character_id{ givm::player_id{ 0 }, 0 } });
        CHECK(target.view_in<givm::execution_state::finished>().result() == givm::game_result::player_1_win);
    }
    else
    {
        CHECK(handlers == std::vector{ givm::character_id{ givm::player_id{ 0 }, 0 }, givm::character_id{ givm::player_id{ 0 }, 1 } });
        CHECK(target.view_in<givm::execution_state::finished>().result() == givm::game_result::both_loss);
    }
}

TEST_CASE("nested input resumes after library copies and moves in both compile modes", "[broadcast][bytecode][compile-mode][raw-input]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    std::vector<givm::hand_card_id> drawn;
    const nested_selection_source source{ &drawn };
    const character_source character{ "NestedCharacter", source.name() };
    const givm::test::named_definition_source<givm::definition_category::card> card{ "NestedCard" };
    auto [library, ids] = givm::test::compile_definitions_with_program(
        mode,
        std::tuple{
            givm::start_round{}, givm::settle{},
            givm::draw_cards{ .position = 0, .count = 1 },
            givm::settle{}, givm::end_game{ givm::game_result::both_loss }
        }, std::tuple{}, source, character, card
    );
    givm::table table{ { .self_player = givm::player_id{ 0 } } };
    const auto card_id = ids.get_id<givm::definition_category::card>(card.name());
    load_deck(table, library, {
        .cards = { card_id, card_id, card_id },
        .characters = { ids.get_id<givm::definition_category::character>(character.name()) }
    }, {});
    givm_test::executor_driver target;
    target.start(library, table);
    zero_random random;
    REQUIRE(givm_test::is_card_selection(target.advance(library, table, random)));
    REQUIRE(drawn.size() == 1);
    CHECK(table[givm::player_id{ 0 }].hand_card_count() == 2);

    auto copied_library = library;
    auto assigned_library = copied_library;
    assigned_library = library;
    auto moved_library = std::move(library);
    auto move_assigned_library = copied_library;
    auto assignment_source = copied_library;
    move_assigned_library = std::move(assignment_source);
    auto copied_target = target;
    auto copied_table = table;
    const auto prefix = drawn;
    const auto resume = [&](givm_test::executor_driver& execution, givm::table& current_table,
                            const givm::definition_library& current_library)
    {
        drawn = prefix;
        for(std::uint32_t index = 0; index < 3; ++index)
        {
            REQUIRE(drawn.size() == index + 1);
            CHECK(execution.with_view<givm::execution_state::card_selection0, givm::execution_state::card_selection1>([&](auto view) -> decltype(auto) { return view.player(); }) == givm::player_id{ 0 });
            execution.submitted(execution.with_view<givm::execution_state::card_selection0, givm::execution_state::card_selection1>([&](auto view) -> decltype(auto) { return view.select(current_library, current_table, random, {}); }));
            REQUIRE(givm_test::is_card_selection(execution.advance(current_library, current_table, random)));
            CHECK(drawn.size() == index + 1);
            execution.submitted(execution.with_view<givm::execution_state::card_selection0, givm::execution_state::card_selection1>([&](auto view) -> decltype(auto) { return view.select(current_library, current_table, random, {}); }));
            const auto state = execution.advance(current_library, current_table, random);
            REQUIRE(state == (index == 2 ? givm::execution_state::finished : givm::execution_state::card_selection0));
        }
        CHECK(current_table.state().round_number == 0);
        CHECK(current_table[givm::player_id{ 0 }].hand_card_count() == 3);
        CHECK(current_table[givm::player_id{ 0 }].deck_card_count() == 0);
        CHECK(execution.view_in<givm::execution_state::finished>().result() == givm::game_result::both_loss);
        std::vector<givm::hand_card_id> hand;
        for(const auto entity : current_table[givm::player_id{ 0 }].hand_cards()) hand.push_back(entity.id());
        CHECK(drawn == hand);
    };
    resume(target, table, moved_library);
    const auto first_events = drawn;
    for(const auto* current_library : { &copied_library, &assigned_library, &move_assigned_library })
    {
        auto execution_copy = copied_target;
        auto table_copy = copied_table;
        resume(execution_copy, table_copy, *current_library);
        CHECK(drawn == first_events);
    }
}

TEST_CASE("consecutive broadcasts mix missing empty and parameterized effects", "[broadcast][effect-input][compile-mode]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    std::vector<givm::character_id> handlers;
    std::uint32_t nested_responses = 0;
    const mixed_response_source source{ &handlers, &nested_responses };
    const character_source character{ "MixedCharacter", source.name() };
    const givm::test::named_definition_source<givm::definition_category::card> card{ "MixedResponseCard" };
    const auto [library, ids] = givm::test::compile_definitions_with_program(mode,
        std::tuple{ givm::start_round{}, givm::settle{}, givm::start_round{}, givm::settle{}, givm::draw_cards{ .position = 0, .count = 1 },
                    givm::settle{}, givm::end_game{ givm::game_result::both_loss } }, std::tuple{}, source, character, card);
    const auto character_id = ids.get_id<givm::definition_category::character>(character.name());
    const auto card_id = ids.get_id<givm::definition_category::card>(card.name());
    givm::table table{ { .self_player = givm::player_id{ 0 } } };
    load_deck(table, library, {
        .cards = { card_id, card_id, card_id },
        .characters = { character_id, character_id, character_id, character_id }
    }, {});
    givm_test::executor_driver execution;
    execution.start(library, table);
    zero_random random;
    auto state = execution.advance(library, table, random);
    while(state == givm::execution_state::active_character_changed)
        state = execution.advance(library, table, random);
    REQUIRE(state == givm::execution_state::finished);
    CHECK(handlers == std::vector<givm::character_id>{
        { givm::player_id{ 0 }, 0 }, { givm::player_id{ 0 }, 1 },
        { givm::player_id{ 0 }, 2 }, { givm::player_id{ 0 }, 3 },
        { givm::player_id{ 0 }, 2 }, { givm::player_id{ 0 }, 3 },
        { givm::player_id{ 0 }, 0 }, { givm::player_id{ 0 }, 1 }
    });
    CHECK(nested_responses == 12);
    CHECK(table[givm::player_id{ 0 }].state().active_character == givm::character_id{ givm::player_id{ 0 }, 2 });
    CHECK(table[givm::player_id{ 0 }].hand_card_count() == 3);
    CHECK(table[givm::player_id{ 0 }].deck_card_count() == 0);
    CHECK(execution.view_in<givm::execution_state::finished>().result() == givm::game_result::both_loss);
}

TEST_CASE("global broadcasts follow acting player, cyclic character and attachment insertion order", "[broadcast][order]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    std::vector<std::string> log;
    const order_source<givm::skill_view> skill{ &log, "Skill" };
    const character_source character{ "OrderCharacter", skill.name() };
    const order_card_source card{ &log };
    const order_source<givm::attachment_view> ordinary_a{ &log, "OrdinaryA" };
    const order_source<givm::attachment_view> ordinary_b{ &log, "OrdinaryB" };
    const order_source<givm::attachment_view> weapon{ &log, "Weapon", { "weapon" } };
    const order_source<givm::attachment_view> artifact{ &log, "Artifact", { "artifact" } };
    const order_source<givm::attachment_view> talent{ &log, "Talent", { "talent" } };
    const order_source<givm::attachment_view> technique{ &log, "Technique", { "technique" } };
    const order_source<givm::combat_status_view> status{ &log, "CombatStatus" };
    const order_source<givm::summon_view> summon{ &log, "Summon" };
    const auto [library, ids] = givm::test::compile_definitions_with_program(mode,
        std::tuple{ givm::start_round{}, givm::settle{}, givm::draw_cards{ .position = 0, .count = 1 },
            givm::draw_cards{ .player = givm::relative_player::opponent, .position = 0, .count = 1 },
            givm::begin_action{}, givm::settle{}, givm::end_game{ givm::game_result::both_loss } }, std::tuple{},
        skill, character, card, ordinary_a, ordinary_b, weapon, artifact, talent, technique, status, summon);
    const auto character_id = ids.get_id<givm::definition_category::character>(character.name());
    const auto card_id = ids.get_id<givm::definition_category::card>(card.name());
    const givm::linked_deck deck{
        .cards = { card_id, card_id, card_id }, .characters = { character_id, character_id, character_id }
    };
    givm::table table{ { .self_player = givm::player_id{ 0 } }, { .active_character = givm::character_id{ givm::player_id{ 0 }, 1 } },
        { .active_character = givm::character_id{ givm::player_id{ 1 }, 2 } } };
    load_deck(table, library, deck, deck);
    givm_test::executor_driver execution;
    execution.start(library, table);
    zero_random random;
    const auto next_selection = [&]
    {
        auto state = execution.advance(library, table, random);
        while(!givm_test::is_action_selection(state))
        {
            REQUIRE((state == givm::execution_state::active_character_changed
                || state == givm::execution_state::action_started || state == givm::execution_state::round_end_declared));
            state = execution.advance(library, table, random);
        }
    };
    const std::vector<std::string> first{
        "0:Skill:1", "0:OrdinaryA:1", "0:Talent:1", "0:Weapon:1", "0:Technique:1", "0:OrdinaryB:1", "0:Artifact:1",
        "0:CombatStatus", "0:Skill:2", "0:Skill:0", "0:Summon", "0:hand:0", "0:deck:0", "0:deck:1"
    };
    const std::vector<std::string> second{
        "1:Skill:2", "1:OrdinaryA:2", "1:Talent:2", "1:Weapon:2", "1:Technique:2", "1:OrdinaryB:2", "1:Artifact:2",
        "1:CombatStatus", "1:Skill:0", "1:Skill:1", "1:Summon", "1:hand:0", "1:deck:0", "1:deck:1"
    };
    auto expected = first;
    expected.insert(expected.end(), second.begin(), second.end());
    next_selection();
    CHECK(log == expected);
    CHECK(table.state().active_player == givm::player_id{ 0 });
    log.clear();
    execution.submitted(execution.with_view<givm::execution_state::action_selection0, givm::execution_state::action_selection1>([&](auto view) -> decltype(auto) { return view.declare_round_end(library, table, random); }));
    next_selection();
    expected = second;
    expected.insert(expected.end(), first.begin(), first.end());
    CHECK(log == expected);
    CHECK(table.state().active_player == givm::player_id{ 1 });
}
}
