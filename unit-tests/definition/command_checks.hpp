#include <array>
#include <cstddef>
#include <limits>
#include <string>
#include <string_view>
#include <tuple>
#include <variant>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <givm/executor.hpp>

#include "../test_source_library.hpp"

namespace givm_test::definition::command_checks
{
namespace
{
    struct invalid_commands_source
    {
        static constexpr auto category = givm::definition_category::support;
        struct definition_type { givm::normal_effect entry; };
        bool* finished;

        constexpr std::string_view name() const noexcept { return "Invalid command source"; }

        definition_type compile(givm::definition_compile_context& context) const
        {
            context.add_normal_effect(std::tuple{ givm::set_energy{} });
            const std::array damages{
                givm::deal_damage{ .target = { givm::relative_player::opponent, 0 }, .value = 1, .multiplier_denominator = 0, .type = givm::damage_type::physical },
                givm::deal_damage{ .target = { givm::relative_player::opponent, 0 }, .value = 2, .multiplier_denominator = 0, .type = static_cast<givm::damage_type>(255) }
            };
            const std::vector<givm::any_command> commands{
                givm::draw_cards{ .player = static_cast<givm::relative_player>(255), .position = 0 },
                damages[0], damages[1],
                givm::set_energy{ .target = { .selection = givm::character_selection::others }, .value = 1 }
            };
            const auto entry = context.add_normal_effect(commands);
            context.add_normal_effect(std::tuple{ givm::end_game{ static_cast<givm::game_result>(255) } });
            *finished = true;
            return { entry };
        }
    };
}

TEST_CASE("root programs report dynamic input commands in every build mode", "[definition][compile][command_check]")
{
    auto sources = givm_test::make_source_library();
    const auto initialization = std::tuple{
        givm::heal{},
        givm::set_energy{ .target = { static_cast<givm::relative_player>(255),
            std::numeric_limits<std::int32_t>::max(), givm::character_selection::all } }
    };
    const auto round = std::tuple{ givm::add_dice{} };
    const auto result = givm::compile(sources, givm_test::basic_sources, initialization, round, { .mode = givm::compile_mode::normal });
    REQUIRE_FALSE(result);
    REQUIRE(result.error().size() == 3);
    const auto& errors = result.error();
    const auto* healing = std::get_if<givm::heal::error_type>(&errors[0].reason);
    const auto* energy = std::get_if<givm::set_energy::error_type>(&errors[1].reason);
    const auto* dice = std::get_if<givm::add_dice::error_type>(&errors[2].reason);
    REQUIRE(healing);
    REQUIRE(energy);
    REQUIRE(dice);
    CHECK(healing->cause == givm::heal::error_type::reason::dynamic_input_in_root);
    CHECK(energy->cause == givm::set_energy::error_type::reason::dynamic_input_in_root);
    CHECK(dice->cause == givm::add_dice::error_type::reason::dynamic_input_in_root);
    CHECK(errors[0].location.program == givm::program_kind::initialization);
    CHECK(errors[0].location.command_index == 0);
    CHECK(errors[1].location.program == givm::program_kind::initialization);
    CHECK(errors[1].location.command_index == 1);
    CHECK(errors[2].location.program == givm::program_kind::round);
    CHECK(errors[2].location.command_index == 0);
    for(const auto& error : errors)
    {
        CHECK(error.location.stage == givm::compile_stage::program);
        CHECK_FALSE(error.location.source);
        CHECK(error.location.source.category == givm::definition_category::null);
        REQUIRE(error.location.program_index);
        CHECK(*error.location.program_index == 0);
    }
}

TEST_CASE("card and targeted end phase commands validate root input and fixed definitions", "[definition][compile][command_check]")
{
    using namespace givm;
    const std::vector<any_command> commands{
        trigger_end_phase{}, play_card{}, return_hand_card{}, transfer_hand_card{}, remove_hand_card{},
        set_card_count{}, add_card_status{}, set_card_status_state{}, modify_card_status_state{}, remove_card_status{},
        play_card{ .definition = card_definition_id{ 99 } },
        trigger_end_phase{ .definition = summon_definition_id{ 99 } },
        transfer_hand_card{ .player = static_cast<relative_player>(255), .definition = card_definition_id{ 99 } }
    };
    const auto sources = givm_test::make_source_library();
    const auto result = givm::compile(sources, givm_test::basic_sources, commands, std::tuple{}, { .mode = compile_mode::normal });
    REQUIRE_FALSE(result);
    const auto& errors = result.error();
    REQUIRE(errors.size() == 14);
    for(std::size_t i = 0; i != 13; ++i) CHECK(errors[i].location.command_index == i);
    CHECK(std::get<play_card_error>(errors[10].reason).cause == play_card_error::reason::invalid_definition);
    CHECK(std::get<trigger_end_phase_error>(errors[11].reason).cause == trigger_end_phase_error::reason::invalid_definition);
    CHECK(std::get<transfer_hand_card_error>(errors[12].reason).cause == transfer_hand_card_error::reason::invalid_player);
    CHECK(std::get<transfer_hand_card_error>(errors[13].reason).cause == transfer_hand_card_error::reason::invalid_definition);
}

TEST_CASE("definition changes require dynamic inputs and character elements validate fixed targets", "[definition][compile][command_check]")
{
    using namespace givm;
    const std::vector<any_command> commands{
        set_skill_definition{}, set_summon_definition{}, set_support_definition{}, set_card_definition{},
        set_character_element{}, set_character_element{
            .character = { static_cast<relative_player>(255), 0, character_selection::all },
            .value = static_cast<element>(255)
        }
    };
    const auto sources = givm_test::make_source_library();
    const auto result = givm::compile(sources, givm_test::basic_sources, commands, std::tuple{}, { .mode = compile_mode::normal });
    REQUIRE_FALSE(result);
    const auto& errors = result.error();
    REQUIRE(errors.size() == 8);
    for(std::size_t i = 0; i != 5; ++i) CHECK(errors[i].location.command_index == i);
    CHECK(std::get<set_skill_definition_error>(errors[0].reason).cause == set_skill_definition_error::reason::dynamic_input_in_root);
    CHECK(std::get<set_summon_definition_error>(errors[1].reason).cause == set_summon_definition_error::reason::dynamic_input_in_root);
    CHECK(std::get<set_support_definition_error>(errors[2].reason).cause == set_support_definition_error::reason::dynamic_input_in_root);
    CHECK(std::get<set_card_definition_error>(errors[3].reason).cause == set_card_definition_error::reason::dynamic_input_in_root);
    using reason = set_character_element_error::reason;
    CHECK(std::get<set_character_element_error>(errors[4].reason).cause == reason::dynamic_input_in_root);
    CHECK(std::get<set_character_element_error>(errors[5].reason).cause == reason::invalid_character_player);
    CHECK(std::get<set_character_element_error>(errors[6].reason).cause == reason::invalid_character_selection);
    CHECK(std::get<set_character_element_error>(errors[7].reason).cause == reason::invalid_element);
}

TEST_CASE("variant command programs collect independent parameter errors with their locations", "[definition][compile][command_check]")
{
    bool finished = false;
    const invalid_commands_source source{ &finished };
    auto sources = givm_test::make_source_library();
    REQUIRE(sources.add(source));
    const auto result = givm::compile(sources, givm_test::basic_sources, std::tuple{}, std::tuple{}, { .mode = givm::compile_mode::normal });
    REQUIRE_FALSE(result);
    REQUIRE(result.error().size() == 6);
    CHECK(finished);
    const auto& errors = result.error();
    for(std::size_t index = 0; index < errors.size(); ++index)
    {
        const auto& location = errors[index].location;
        CHECK(location.stage == givm::compile_stage::program);
        REQUIRE(location.source);
        CHECK(location.source.name == "Invalid command source");
        CHECK(location.source.category == givm::definition_category::support);
        CHECK(location.program == givm::program_kind::effect);
        CHECK(location.program_index == (index < 5 ? 1 : 2));
    }
    const auto* drawing = std::get_if<givm::draw_cards::error_type>(&errors[0].reason);
    REQUIRE(drawing);
    CHECK(drawing->cause == givm::draw_cards::error_type::reason::invalid_player);
    CHECK(drawing->value == 255);
    CHECK(errors[0].location.command_index == 0);
    for(std::size_t index = 0; index < 3; ++index)
    {
        const auto* error = std::get_if<givm::deal_damage::error_type>(&errors[index + 1].reason);
        REQUIRE(error);
        CHECK(error->cause == (index < 2
            ? givm::deal_damage::error_type::reason::zero_multiplier_denominator
            : givm::deal_damage::error_type::reason::invalid_damage_type));
        CHECK(errors[index + 1].location.command_index == (index == 0 ? 1 : 2));
    }
    const auto* energy = std::get_if<givm::set_energy::error_type>(&errors[4].reason);
    const auto* end = std::get_if<givm::end_game::error_type>(&errors[5].reason);
    REQUIRE(energy);
    REQUIRE(end);
    CHECK(energy->cause == givm::set_energy::error_type::reason::invalid_target_selection);
    CHECK(errors[4].location.command_index == 3);
    CHECK(end->cause == givm::end_game::error_type::reason::invalid_result);
    CHECK(end->value == 255);
    CHECK(errors[5].location.command_index == 0);

    const auto damage_message = givm::error_string(std::get<givm::deal_damage::error_type>(errors[3].reason));
    CHECK(damage_message.find("type") != std::string::npos);
    CHECK(damage_message.find("255") != std::string::npos);
}

TEST_CASE("fixed commands reject definition IDs outside the selected library", "[definition][compile][command_check]")
{
    const givm_test::reaction_source<givm::definition_category::card> card{ "Outside card" };
    auto other_sources = givm_test::make_source_library();
    REQUIRE(other_sources.add(card));
    const auto compiled = givm::compile(other_sources, givm_test::basic_sources,
        std::tuple{}, std::tuple{}, { .mode = givm::compile_mode::normal });
    REQUIRE(compiled);
    const auto card_id = compiled->id_map.get_id<givm::definition_category::card>(card.name());
    auto sources = givm_test::make_source_library();
    const auto result = givm::compile(sources, givm_test::basic_sources,
        std::tuple{ givm::insert_deck_card{ givm::player_id{ 0 }, card_id } },
        std::tuple{}, { .mode = givm::compile_mode::normal });
    REQUIRE_FALSE(result);
    REQUIRE(result.error().size() == 1);
    const auto* error = std::get_if<givm::insert_deck_card::error_type>(&result.error()[0].reason);
    REQUIRE(error);
    CHECK(error->cause == givm::insert_deck_card::error_type::reason::invalid_definition);
    CHECK(error->value == card_id.value());
    CHECK(error->limit == 0);
    const auto message = givm::error_string(*error);
    CHECK(message.find("definition ID 0") != std::string::npos);
    CHECK(message.find("[0, 0)") != std::string::npos);
}

TEST_CASE("fixed relative root commands retain their externally supplied player contract", "[definition][compile][command_check]")
{
    auto sources = givm_test::make_source_library();
    const std::vector<givm::any_command> initialization{
        givm::shuffle_deck{ givm::player_id{ 0 } },
        givm::set_energy{ .target = { givm::relative_player::self }, .value = 1 },
        givm::modify_energy{ .target = { givm::relative_player::opponent, 0, givm::character_selection::all }, .delta = -1 },
        givm::end_game{ givm::game_result::both_loss }
    };
    const auto result = givm::compile(sources, givm_test::basic_sources, initialization, std::tuple{}, { .mode = givm::compile_mode::normal });
    REQUIRE(result);
}
}
