#include <array>
#include <cstdint>
#include <string_view>
#include <tuple>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <givm/executor.hpp>

#include "../../table/test_definition_library.hpp"
#include "../test_character_source.hpp"

namespace givm_test::executor_instructions::apply_element
{
namespace
{
    struct reaction_log
    {
        std::vector<int> order;
        bool take_over = false;
        givm::element replacement_element = givm::element::none;
        givm::element incoming = givm::element::none;
        givm::element_aura reacted_aura = givm::element_aura::none;
        givm::elemental_reaction reaction = givm::elemental_reaction::none;
        givm::element_application_cause cause = givm::element_application_cause::effect;
    };

    struct reaction_observer_source
    {
        static constexpr auto category = givm::definition_category::character;

        struct definition_type
        {
            reaction_log* log;
            givm::immediate_effect replacement_entry;
            givm::tag_id replacement;
        };

        reaction_log* log;

        auto tags() const { return std::array{ std::string_view{ "TestReactionReplacement" } }; }

        constexpr std::string_view name() const noexcept
        {
            return "ReactionObserver";
        }

        definition_type compile(givm::definition_compile_context& context) const
        {
            return {
                .log = log,
                .replacement_entry = context.add_immediate_effect(
                    std::tuple{
                        givm::apply_element{ .source = { givm::relative_player::self, 0 }, .target = { givm::relative_player::opponent, 0 }, .element = givm::element::none },
                        givm::apply_element{ .source = { givm::relative_player::self, 0 }, .target = { givm::relative_player::opponent, 0 }, .element = log->replacement_element }
                    }
                ),
                .replacement = *context.find_tag("TestReactionReplacement")
            };
        }

        static givm::immediate_effect handle(
            const definition_type& data,
            givm::elemental_reaction_will_occur& event,
            givm::handle_context<givm::skill_view, givm::event_category::immediate>& context, std::uint32_t = 0)
        {
            data.log->order.push_back(1);
            data.log->incoming = event.incoming_element;
            data.log->reacted_aura = event.reacted_aura;
            data.log->reaction = event.reaction.slot();
            data.log->cause = event.cause;
            if(data.log->take_over)
            {
                event.cancel_default_effects = true;
                return context.invoke(data.replacement_entry);
            }
            return {};
        }

        static givm::normal_effect handle(
            const definition_type& data,
            givm::after_elemental_reaction&,
            givm::handle_context<givm::skill_view>&, std::uint32_t = 0)
        {
            data.log->order.push_back(2);
            return {};
        }
    };

    struct zero_random
    {
        std::uint32_t operator()() const noexcept
        {
            return 0;
        }
    };

}

TEST_CASE("apply_element exposes aura changes and both reaction events", "[apply_element]")
{
    const bool observed = GENERATE(false, true);
    reaction_log log;
    givm::element incoming = givm::element::hydro;
    givm::element_aura initial_aura = givm::element_aura::none;
    givm::element_aura expected_aura = givm::element_aura::hydro;
    SECTION("non-reactive application") {}
    SECTION("default reaction")
    {
        initial_aura = givm::element_aura::cryo;
        incoming = givm::element::pyro;
        expected_aura = givm::element_aura::none;
    }
    SECTION("Cryo Dendro reaction preserves the Dendro aura")
    {
        initial_aura = givm::element_aura::cryo_dendro;
        incoming = givm::element::pyro;
        expected_aura = givm::element_aura::dendro;
    }
    SECTION("superconduct, electro-charged and swirl applied without damage leave the standby unharmed")
    {
        initial_aura = givm::element_aura::electro;
        incoming = GENERATE(givm::element::cryo, givm::element::hydro, givm::element::anemo);
        expected_aura = givm::element_aura::none;
    }
    SECTION("reaction replacement preserves default aura consumption")
    {
        initial_aura = givm::element_aura::hydro;
        incoming = givm::element::pyro;
        log.take_over = true;
        log.replacement_element = givm::element::dendro;
        expected_aura = givm::element_aura::none;
    }
    const auto observer = givm::test::with_passive_skill(reaction_observer_source{ &log });
    const givm::test::initialized_character_source victim{ "Victim", { .max_health = 10, .health = 10, .aura = initial_aura } };
    constexpr givm::character_id source{ givm::player_id{ 0 }, 0 };
    constexpr givm::character_id affected{ givm::player_id{ 1 }, 0 };
    const auto [library, ids] = givm::test::compile_definitions_with_program(
        observed ? givm::compile_mode::observed : givm::compile_mode::normal,
        std::tuple{
            givm::apply_element{ .source = givm::relative_character_target{ givm::relative_player::self, 0 }, .target = givm::relative_character_target{ givm::relative_player::opponent, 0 }, .element = incoming },
            givm::settle{}, givm::end_game{ .result = givm::game_result::both_loss }
        }, std::tuple{}, observer, victim
    );
    givm::table table{ { .self_player = givm::player_id{ 0 } },
        { .active_character = givm::character_id{ givm::player_id{ 0 }, 0 } },
        { .active_character = givm::character_id{ givm::player_id{ 1 }, 0 } } };
    const auto victim_id = ids.get_id<givm::definition_category::character>(victim.name());
    load_deck(table, library,
        { .characters = { ids.get_id<givm::definition_category::character>(observer.name()) } },
        { .characters = { victim_id, victim_id } });
    givm_test::executor_driver target;
    target.start(library, table);
    zero_random random;
    REQUIRE(target.advance(library, table, random)
        == givm::execution_state::finished);
    CHECK(table[affected].state().aura == expected_aura);
    CHECK(table[givm::character_id{ givm::player_id{ 1 }, 1 }].state().health == 10);
    if(initial_aura == givm::element_aura::none)
    {
        CHECK(log.order.empty());
    }
    else
    {
        CHECK(log.order == std::vector{ 1, 2 });
        CHECK(log.incoming == incoming);
        CHECK(log.reacted_aura == initial_aura);
        CHECK(log.reaction == givm::reaction_from_aura(initial_aura, incoming));
        CHECK(log.cause == givm::element_application_cause::effect);
    }
}
}
