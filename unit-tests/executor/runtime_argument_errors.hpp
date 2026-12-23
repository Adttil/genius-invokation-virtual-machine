#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <tuple>
#include <variant>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <givm/givm.hpp>

#include "../table/test_definition_library.hpp"

#ifndef NDEBUG
namespace givm_test::executor::runtime_argument_errors
{
    TEST_CASE("missing entity diagnostics retain the owner and distinguish definition zero from an equipment slot",
        "[command_input_error]")
    {
        const givm::character_id owner{ givm::player_id{ 0 }, 0 };
        const givm::missing_entity_argument by_definition{ "skill", owner, givm::skill_definition_id{ 0 } };
        CHECK(by_definition.owner.get<givm::character_id>() == owner);
        CHECK(by_definition.definition.get<givm::skill_definition_id>().value() == 0);
        CHECK(by_definition.equipment == givm::equipment_type::none);
        const auto text = givm::error_string(givm::command_input_error_reason{ by_definition });
        CHECK(text.find("definition=skill") != std::string::npos);
        CHECK(text.find("equipment=") == std::string::npos);

        const givm::missing_entity_argument by_slot{ "equipment", owner, {}, givm::equipment_type::weapon };
        CHECK_FALSE(by_slot.definition);
        CHECK(by_slot.equipment == givm::equipment_type::weapon);
        CHECK_FALSE(givm::missing_entity_argument{ "character" }.owner);
    }

    enum class scenario
    {
        invalid_character,
        invalid_skill_definition,
        invalid_character_element,
        removed_summon,
        duplicate_deck_card,
        insufficient_dice,
        invalid_initial_damage,
        invalid_modified_damage,
        generate_then_remove_dice
    };

    inline givm::dice_counts one_die()
    {
        givm::dice_counts result{};
        result[givm::elemental_dice::cryo] = 1;
        return result;
    }

    struct argument_source
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type
        {
            scenario selected;
            givm::normal_effect effect;
            givm::normal_effect create;
            bool* observed;
        };

        scenario selected;
        bool* observed;

        std::string_view name() const { return "RuntimeArgumentSource"; }
        auto summon_dependencies() const
        {
            return std::array<std::string_view, 1>{ "RuntimeArgumentSummon" };
        }
        definition_type compile(givm::definition_compile_context& context) const
        {
            const auto summon = context.resolve_id<givm::definition_category::summon>("RuntimeArgumentSummon");
            const auto create = context.add_normal_effect(std::tuple{
                givm::add_summon{ .definition = summon, .state = { .value = 1, .usages = 1 } }
            });
            std::vector<givm::any_command> commands;
            switch(selected)
            {
            case scenario::invalid_character: commands.emplace_back(givm::set_energy{}); break;
            case scenario::invalid_skill_definition: commands.emplace_back(givm::set_skill_definition{}); break;
            case scenario::invalid_character_element: commands.emplace_back(givm::set_character_element{}); break;
            case scenario::removed_summon:
                commands.emplace_back(givm::remove_summon{});
                commands.emplace_back(givm::set_summon_state{});
                break;
            case scenario::duplicate_deck_card: commands.emplace_back(givm::draw_cards{}); break;
            case scenario::insufficient_dice: commands.emplace_back(givm::remove_dice{}); break;
            case scenario::invalid_initial_damage:
            case scenario::invalid_modified_damage: commands.emplace_back(givm::deal_damage{}); break;
            case scenario::generate_then_remove_dice:
                commands.emplace_back(givm::add_dice{ .player = givm::relative_player::self, .dice = one_die() });
                commands.emplace_back(givm::remove_dice{});
                break;
            }
            return { selected, context.add_normal_effect(commands), create, observed };
        }
        static givm::character_state query(const definition_type&, const givm::character_initial_state&)
        {
            return { .max_health = 10, .max_energy = 3, .health = 10 };
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::round_started&, givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            const auto self = context.entity().character();
            switch(data.selected)
            {
            case scenario::invalid_skill_definition:
                return context.invoke(data.effect, givm::set_skill_definition_input{
                    context.entity().id(), givm::skill_definition_id{ 99 } });
            case scenario::invalid_character_element:
                return context.invoke(data.effect, givm::set_character_element_input{ self.id(), static_cast<givm::element>(255) });
            case scenario::invalid_character:
            {
                auto target = self.id();
                target = givm::character_id{ target.player_id(), target.index() + 20 };
                return context.invoke(data.effect, givm::set_energy_input{ target, 1 });
            }
            case scenario::removed_summon:
            {
                auto summons = self.player().summons();
                if(summons.begin() == summons.end()) return context.invoke(data.create);
                const auto id = (*summons.begin()).id();
                const std::array ids{ id };
                const std::array changes{ givm::set_summon_state_input::change{ id, { .value = 2, .usages = 2 } } };
                return context.invoke(data.effect, givm::remove_summon_input{ ids }, givm::set_summon_state_input{ changes });
            }
            case scenario::duplicate_deck_card:
            {
                auto cards = self.player().deck_cards();
                const auto id = (*cards.begin()).id();
                const std::array ids{ id, id };
                return context.invoke(data.effect, givm::draw_cards_input{ ids });
            }
            case scenario::insufficient_dice:
            case scenario::generate_then_remove_dice:
                *data.observed = self.player().state().dice.total() == 0;
                return context.invoke(data.effect, givm::remove_dice_input{ self.player().id(), one_die() });
            case scenario::invalid_initial_damage:
            case scenario::invalid_modified_damage:
            {
                const std::array damages{ givm::damage{
                    .source = self.id(), .target = self.id(), .value = 1,
                    .multiplier_denominator = static_cast<std::uint16_t>(data.selected == scenario::invalid_initial_damage ? 0 : 1),
                    .type = givm::damage_type::physical
                } };
                return context.invoke(data.effect, givm::deal_damage_input{ damages });
            }
            }
            return {};
        }
        static givm::immediate_effect handle(const definition_type& data,
            givm::damage_calculation& event, givm::handle_context<givm::skill_view, givm::event_category::immediate>&, std::uint32_t = 0)
        {
            if(data.selected == scenario::invalid_modified_damage)
            {
                *data.observed = true;
                event.multiplier_denominator = 0;
            }
            return {};
        }
    };

    template<class TCheck>
    void with_fixture(scenario selected, TCheck check)
    {
        bool observed = false;
        const auto source = givm::test::with_passive_skill(argument_source{ selected, &observed });
        const givm::test::named_definition_source<givm::definition_category::summon> summon{ "RuntimeArgumentSummon" };
        const givm::test::named_definition_source<givm::definition_category::card> card{ "RuntimeArgumentCard" };
        std::vector<givm::any_command> initialization{ givm::start_round{}, givm::settle{} };
        if(selected == scenario::removed_summon) { initialization.emplace_back(givm::start_round{}); initialization.emplace_back(givm::settle{}); }
        initialization.emplace_back(givm::settle{});
    initialization.emplace_back(givm::end_game{ givm::game_result::both_loss });
        const auto [library, ids] = givm::test::compile_definitions_with_program(givm::compile_mode::normal,
            initialization, std::tuple{}, source, summon, card);
        givm::table table{ {}, { .active_character = givm::character_id{ givm::player_id{ 0 }, 0 } } };
        load_deck(table, library, {
            .cards = { ids.get_id<givm::definition_category::card>(card.name()) },
            .characters = { ids.get_id<givm::definition_category::character>(source.name()) }
        }, {});
        givm_test::executor_driver execution;
        execution.start(library, table);
        auto random = []() -> std::uint32_t { return 0; };
        check(execution, library, table, random, observed);
    }

    TEST_CASE("runtime argument diagnostics identify out of range and removed entities", "[runtime-input][debug]")
    {
        for(const auto selected : { scenario::invalid_character, scenario::removed_summon })
            with_fixture(selected, [&](auto& execution, const auto& library, auto& table, auto& random, bool&)
            {
                try
                {
                    execution.advance(library, table, random);
                    FAIL("invalid runtime entity did not throw");
                }
                catch(const givm::command_input_error& error)
                {
                    const auto* reason = std::get_if<givm::invalid_entity_argument>(&error.reason);
                    REQUIRE(reason);
                    if(selected == scenario::invalid_character)
                    {
                        CHECK(error.command == "set_energy");
                        CHECK(reason->cause == givm::invalid_entity_argument::reason::out_of_range);
                        REQUIRE(reason->entity.template holds<givm::entity_category::character>());
                        CHECK(reason->entity.template get<givm::entity_category::character>().index() == 20);
                    }
                    else
                    {
                        CHECK(error.command == "set_summon_state");
                        CHECK(reason->cause == givm::invalid_entity_argument::reason::removed);
                        auto summons = table[givm::player_id{ 0 }].summons();
                        CHECK(summons.begin() == summons.end());
                    }
                    CHECK(std::string{ error.what() }.find(error.command) != std::string::npos);
                }
            });
    }

    TEST_CASE("definition and element changes diagnose invalid dynamic values before writing", "[runtime-input][debug][definition_change]")
    {
        for(const auto selected : { scenario::invalid_skill_definition, scenario::invalid_character_element })
            with_fixture(selected, [&](auto& execution, const auto& library, auto& table, auto& random, bool&)
            {
                const givm::character_id actor{ givm::player_id{ 0 }, 0 };
                const givm::skill_id skill{ actor, 0 };
                const auto original = table[skill].definition_id();
                const auto element = table[actor].state().element;
                try
                {
                    execution.advance(library, table, random);
                    FAIL("invalid dynamic value did not throw");
                }
                catch(const givm::command_input_error& error)
                {
                    if(selected == scenario::invalid_skill_definition)
                    {
                        CHECK(error.command == "set_skill_definition");
                        const auto& reason = std::get<givm::invalid_definition_argument>(error.reason);
                        CHECK(reason.category == givm::definition_category::skill);
                        CHECK(reason.value == 99);
                    }
                    else
                    {
                        CHECK(error.command == "set_character_element");
                        CHECK(std::get<givm::invalid_enum_argument>(error.reason).value == 255);
                    }
                }
                CHECK(table[skill].definition_id() == original);
                CHECK(table[actor].state().element == element);
            });
    }

    TEST_CASE("runtime draw validates the entire ID batch before transferring cards", "[runtime-input][debug][draw]")
    {
        with_fixture(scenario::duplicate_deck_card, [](auto& execution, const auto& library, auto& table, auto& random, bool&)
        {
            try
            {
                execution.advance(library, table, random);
                FAIL("duplicate deck card did not throw");
            }
            catch(const givm::command_input_error& error)
            {
                CHECK(error.command == "draw_cards");
                const auto* reason = std::get_if<givm::duplicate_entity_argument>(&error.reason);
                REQUIRE(reason);
                CHECK(reason->first_index == 0);
                CHECK(reason->index == 1);
                CHECK(table[givm::player_id{ 0 }].deck_card_count() == 1);
                CHECK(table[givm::player_id{ 0 }].hand_card_count() == 0);
            }
        });
    }

    TEST_CASE("runtime dice requirements use the state when the command executes", "[runtime-input][debug][dice]")
    {
        with_fixture(scenario::insufficient_dice, [](auto& execution, const auto& library, auto& table, auto& random, bool& observed)
        {
            try
            {
                execution.advance(library, table, random);
                FAIL("missing dice did not throw");
            }
            catch(const givm::command_input_error& error)
            {
                CHECK(error.command == "remove_dice");
                const auto* reason = std::get_if<givm::insufficient_dice_argument>(&error.reason);
                REQUIRE(reason);
                CHECK(reason->requested[givm::elemental_dice::cryo] == 1);
                CHECK(reason->available.total() == 0);
                CHECK(observed);
                CHECK(table[givm::player_id{ 0 }].state().dice.total() == 0);
            }
        });
        with_fixture(scenario::generate_then_remove_dice, [](auto& execution, const auto& library, auto& table, auto& random, bool& observed)
        {
            CHECK(execution.advance(library, table, random) == givm::execution_state::finished);
            CHECK(observed);
            CHECK(table[givm::player_id{ 0 }].state().dice.total() == 0);
        });
    }

    TEST_CASE("runtime damage validates initial and response modified denominators", "[runtime-input][debug][damage]")
    {
        for(const auto selected : { scenario::invalid_initial_damage, scenario::invalid_modified_damage })
            with_fixture(selected, [&](auto& execution, const auto& library, auto& table, auto& random, bool& observed)
            {
                try
                {
                    execution.advance(library, table, random);
                    FAIL("zero damage denominator did not throw");
                }
                catch(const givm::command_input_error& error)
                {
                    CHECK(error.command == "deal_damage");
                    const auto* reason = std::get_if<givm::invalid_numeric_argument>(&error.reason);
                    REQUIRE(reason);
                    CHECK(reason->field == "multiplier_denominator");
                    CHECK(reason->value == 0);
                    CHECK(observed == (selected == scenario::invalid_modified_damage));
                    CHECK(table[givm::character_id{ givm::player_id{ 0 }, 0 }].state().health == 10);
                }
            });
    }
}
#endif
