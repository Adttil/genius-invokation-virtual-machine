#include <givm/executor.hpp>

#include "program_writer.hpp"
#include "commands.hpp"
namespace givm::detail
{
    template<class T> inline constexpr std::string_view debug_command_name;
    template<> inline constexpr std::string_view debug_command_name<insert_deck_card> = "insert_deck_card";
    template<> inline constexpr std::string_view debug_command_name<enter_character> = "enter_character";
    template<> inline constexpr std::string_view debug_command_name<shuffle_deck> = "shuffle_deck";
    template<> inline constexpr std::string_view debug_command_name<set_active_character> = "set_active_character";
    template<> inline constexpr std::string_view debug_command_name<swap_character_positions> = "swap_character_positions";
    template<> inline constexpr std::string_view debug_command_name<set_character_element> = "set_character_element";
    template<> inline constexpr std::string_view debug_command_name<select_active_character_both> = "select_active_character_both";
    template<> inline constexpr std::string_view debug_command_name<draw_cards> = "draw_cards";
    template<> inline constexpr std::string_view debug_command_name<return_hand_card> = "return_hand_card";
    template<> inline constexpr std::string_view debug_command_name<transfer_hand_card> = "transfer_hand_card";
    template<> inline constexpr std::string_view debug_command_name<swap_hand_cards> = "swap_hand_cards";
    template<> inline constexpr std::string_view debug_command_name<remove_hand_card> = "remove_hand_card";
    template<> inline constexpr std::string_view debug_command_name<set_card_count> = "set_card_count";
    template<> inline constexpr std::string_view debug_command_name<set_card_definition> = "set_card_definition";
    template<> inline constexpr std::string_view debug_command_name<add_card_status> = "add_card_status";
    template<> inline constexpr std::string_view debug_command_name<set_card_status_state> = "set_card_status_state";
    template<> inline constexpr std::string_view debug_command_name<modify_card_status_state> = "modify_card_status_state";
    template<> inline constexpr std::string_view debug_command_name<remove_card_status> = "remove_card_status";
    template<> inline constexpr std::string_view debug_command_name<create_hand_card> = "create_hand_card";
    template<> inline constexpr std::string_view debug_command_name<discard_hand_card> = "discard_hand_card";
    template<> inline constexpr std::string_view debug_command_name<discard_deck_cards> = "discard_deck_cards";
    template<> inline constexpr std::string_view debug_command_name<add_support> = "add_support";
    template<> inline constexpr std::string_view debug_command_name<set_support_state> = "set_support_state";
    template<> inline constexpr std::string_view debug_command_name<set_support_definition> = "set_support_definition";
    template<> inline constexpr std::string_view debug_command_name<modify_support_state> = "modify_support_state";
    template<> inline constexpr std::string_view debug_command_name<remove_support> = "remove_support";
    template<> inline constexpr std::string_view debug_command_name<transfer_support> = "transfer_support";
    template<> inline constexpr std::string_view debug_command_name<summon> = "summon";
    template<> inline constexpr std::string_view debug_command_name<add_summon> = "add_summon";
    template<> inline constexpr std::string_view debug_command_name<set_summon_state> = "set_summon_state";
    template<> inline constexpr std::string_view debug_command_name<set_summon_definition> = "set_summon_definition";
    template<> inline constexpr std::string_view debug_command_name<modify_summon_state> = "modify_summon_state";
    template<> inline constexpr std::string_view debug_command_name<remove_summon> = "remove_summon";
    template<> inline constexpr std::string_view debug_command_name<trigger_end_phase> = "trigger_end_phase";
    template<> inline constexpr std::string_view debug_command_name<generate_combat_status> = "generate_combat_status";
    template<> inline constexpr std::string_view debug_command_name<add_combat_status> = "add_combat_status";
    template<> inline constexpr std::string_view debug_command_name<set_combat_status_state> = "set_combat_status_state";
    template<> inline constexpr std::string_view debug_command_name<modify_combat_status_state> = "modify_combat_status_state";
    template<> inline constexpr std::string_view debug_command_name<remove_combat_status> = "remove_combat_status";
    template<> inline constexpr std::string_view debug_command_name<attach> = "attach";
    template<> inline constexpr std::string_view debug_command_name<set_attachment_state> = "set_attachment_state";
    template<> inline constexpr std::string_view debug_command_name<modify_attachment_state> = "modify_attachment_state";
    template<> inline constexpr std::string_view debug_command_name<add_attachment> = "add_attachment";
    template<> inline constexpr std::string_view debug_command_name<transfer_attachment> = "transfer_attachment";
    template<> inline constexpr std::string_view debug_command_name<remove_attachment> = "remove_attachment";
    template<> inline constexpr std::string_view debug_command_name<givm::replace_cards> = "replace_cards";
    template<> inline constexpr std::string_view debug_command_name<replace_cards_both> = "replace_cards_both";
    template<> inline constexpr std::string_view debug_command_name<start_round> = "start_round";
    template<> inline constexpr std::string_view debug_command_name<begin_action> = "begin_action";
    template<> inline constexpr std::string_view debug_command_name<skip_action> = "skip_action";
    template<> inline constexpr std::string_view debug_command_name<use_skill> = "use_skill";
    template<> inline constexpr std::string_view debug_command_name<play_card> = "play_card";
    template<> inline constexpr std::string_view debug_command_name<set_skill_state> = "set_skill_state";
    template<> inline constexpr std::string_view debug_command_name<set_skill_definition> = "set_skill_definition";
    template<> inline constexpr std::string_view debug_command_name<set_energy> = "set_energy";
    template<> inline constexpr std::string_view debug_command_name<modify_energy> = "modify_energy";
    template<> inline constexpr std::string_view debug_command_name<end_round> = "end_round";
    template<> inline constexpr std::string_view debug_command_name<end_game> = "end_game";
    template<> inline constexpr std::string_view debug_command_name<start_dice_roll_phase> = "start_dice_roll_phase";
    template<> inline constexpr std::string_view debug_command_name<reroll_dice> = "reroll_dice";
    template<> inline constexpr std::string_view debug_command_name<add_dice> = "add_dice";
    template<> inline constexpr std::string_view debug_command_name<remove_dice> = "remove_dice";
    template<> inline constexpr std::string_view debug_command_name<convert_dice> = "convert_dice";
    template<> inline constexpr std::string_view debug_command_name<start_battle> = "start_battle";
    template<> inline constexpr std::string_view debug_command_name<deal_damage> = "deal_damage";
    template<> inline constexpr std::string_view debug_command_name<apply_element> = "apply_element";
    template<> inline constexpr std::string_view debug_command_name<heal> = "heal";
    template<> inline constexpr std::string_view debug_command_name<set_health> = "set_health";
    template<> inline constexpr std::string_view debug_command_name<increase_max_health> = "increase_max_health";
    template<> inline constexpr std::string_view debug_command_name<return_response> = "return_response";
    template<> inline constexpr std::string_view debug_command_name<defer_effect> = "defer_effect";
    template<> inline constexpr std::string_view debug_command_name<defer_routine> = "defer_routine";
    template<> inline constexpr std::string_view debug_command_name<select> = "select";
    template<> inline constexpr std::string_view debug_command_name<end_segment> = "end_segment";
    template<> inline constexpr std::string_view debug_command_name<settle> = "settle";

    constinit const std::array<std::string_view, command_input_types::size()> debug_input_command_names = []
    {
        std::array<std::string_view, command_input_types::size()> result{};
        command_types::each([&]<class T>
        {
            if constexpr(requires { typename T::input_type; })
                result[command_input_types::index_of<typename T::input_type>()] = debug_command_name<T>;
        });
        return result;
    }();
}

namespace givm::detail
{
    template<class TInputTypes, class T>
    requires (not requires { typename T::input_type; })
    constexpr std::size_t input_marker(const T&) noexcept { return std::size_t(-1); }
}

namespace givm::detail
{
    std::size_t append_commands(program_writer& writer, std::span<const any_command> commands, compile_mode mode,
        const definition_compile_context& context, program_kind kind, std::vector<compile_error>& errors, compile_location location,
        effect_input_records& input_records, event_category category = event_category::normal
    )
    {
        std::size_t inputs_count = 0;
        std::size_t command_index = 0;
        const auto append_command = [&](const auto& command)
        {
            location.command_index = command_index++;
            if constexpr(std::same_as<std::remove_cvref_t<decltype(command)>, end_segment>
                || std::same_as<std::remove_cvref_t<decltype(command)>, settle>)
            {
                if(category == event_category::immediate)
                {
                    errors.push_back({ location, effect_command_not_allowed{ category,
                        debug_command_name<std::remove_cvref_t<decltype(command)>> } });
                    return;
                }
            }
            if constexpr(requires { typename std::remove_cvref_t<decltype(command)>::error_type; })
            {
                auto command_errors = check(command, context, kind);
                for(auto& error : command_errors) errors.push_back({ location, std::move(error) });
                if(not command_errors.empty()) return;
            }
            if constexpr(std::same_as<std::remove_cvref_t<decltype(command)>, defer_effect>)
            {
                if(command.input.entry())
                {
                    const effect_input_validator validator{ input_records.view() };
                    if(auto error = validator.check_value(command.input))
                    {
                        errors.push_back({ location, fixed_effect_input_error{ std::move(error->reason) } });
                        return;
                    }
                }
            }
            const auto marker = input_marker<command_input_types>(command);
            if(marker != size_t(-1))
            {
                ++inputs_count;
                if(kind == program_kind::effect)
                    input_records.inputs.push_back({ marker, *location.command_index,
                        debug_command_name<std::remove_cvref_t<decltype(command)>> });
            }
            if constexpr(std::same_as<std::remove_cvref_t<decltype(command)>, return_response>)
                compile_effect_return(writer, command, category);
            else if constexpr(requires { compile(writer, command, mode, context); })
                compile(writer, command, mode, context);
            else compile(writer, command, mode);
        };
        for(const auto& command : commands)
        {
            command.visit(append_command);
            if(command.holds<return_response>()) break;
        }
        return inputs_count;
    }
}

namespace givm
{
    definition_library::definition_library(
        const issued_id_map& id_map, const reaction_definition_names& basics, const compile_options& options)
    : program_(sizeof(detail::execute_fn), 0), settlement_{ options.settlement }, reaction_owner_{ options.reaction_owner },
      simultaneous_defeat_{ options.simultaneous_defeat }, dying_{ options.dying },
      tag_names_(id_map.tag_names().begin(), id_map.tag_names().end()),
      public_tag_count_(id_map.public_tag_count()),
      default_reactions_{}
    {
        for(std::size_t index = 0; index != elemental_reaction_count; ++index)
            default_reactions_[index] = id_map.get_id<definition_category::reaction>(basics[static_cast<elemental_reaction>(index + 1)]);
        constexpr std::array<std::string_view, static_cast<size_t>(givm::equipment_type::none)> equipment_tag_names{
            "weapon", "artifact", "talent", "technique"
        };
        for(size_t index = 0; index != equipment_tags_.size(); ++index)
        {
            if(id_map.has_tag(equipment_tag_names[index]))
            {
                equipment_tags_[index] = id_map.get_tag_id(equipment_tag_names[index]);
            }
        }
        if(id_map.has_tag("hidden_skill")) hidden_skill_tag_ = id_map.get_tag_id("hidden_skill");
        if(id_map.has_tag("normal_as_plunging")) normal_as_plunging_tag_ = id_map.get_tag_id("normal_as_plunging");
        if(id_map.has_tag("preparing_skill")) preparing_skill_tag_ = id_map.get_tag_id("preparing_skill");
        if(id_map.has_tag("control")) control_tag_ = id_map.get_tag_id("control");
        if(id_map.has_tag("control_immunity")) control_immunity_tag_ = id_map.get_tag_id("control_immunity");
        if(id_map.has_tag("remove_at_zero_usages"))
            remove_at_zero_usages_tag_ = id_map.get_tag_id("remove_at_zero_usages");
    }

    template<definition_category TDefinitionType>
    void definition_library::compile_source(
        const detail::compile_definition<TDefinitionType>& definition,
        const issued_id_map& id_map,
        const detail::compile_definitions& definitions,
        compile_mode mode,
        std::vector<compile_error>& errors,
        detail::effect_input_records& input_records
    )
    {
        auto& bucket = bucket_for<TDefinitionType>();
        optional_definition_id<definition_category::history_summary> own_history;
        if constexpr((TDefinitionType == definition_category::history_summary))
            own_history = definition.id;
        definition_compile_context context{ id_map, definitions, default_reactions_, program_, *definition.declarations,
            mode, history_layouts_, own_history, true, errors,
            compile_stage::definition, definition_name{ TDefinitionType, std::string{ bucket.names[definition.id.value()] } },
            input_records
        };
        auto& data = bucket.data[definition.id.value()];
        const auto errors_before = errors.size();
        data = definition.source->compile(context);
        if(errors.size() != errors_before) return;
        if constexpr(supported_queries<TDefinitionType>::size() != 0)
        {
            supported_queries<TDefinitionType>::each([&]<class TQuery>
            {
                if constexpr(std::is_empty_v<TQuery>)
                {
                    constexpr auto index = supported_queries<TDefinitionType>::template index_of<TQuery>();
                    auto query_fn = std::get<index>(definition.static_queries);
                    if(not query_fn) query_fn = detail::default_query<TQuery>;
                    std::get<index>(bucket.queries).push_back(query_fn(data, TQuery{}));
                }
            });
        }
    }

    void definition_library::prepare_history_layouts(const detail::compile_definitions& definitions, const issued_id_map& ids, compile_mode mode,
        std::vector<compile_error>& errors, detail::effect_input_records& input_records)
    {
        history_layouts_.resize(ids.definition_count<definition_category::history_summary>());
        const auto& summaries = std::get<static_cast<std::size_t>(definition_category::history_summary)>(definitions);
        for(const auto& definition : summaries)
        {
            const auto& source = *definition.source;
            const auto id = definition.id;
            definition_compile_context context{ ids, definitions, default_reactions_, program_, *definition.declarations, mode, history_layouts_, id, false,
                errors, compile_stage::history_layout, definition_name{ definition_category::history_summary,
                    std::string{ definition.bucket->names[id.value()] } }, input_records
            };
            auto& layout = history_layouts_[id.value()];
            std::vector<std::size_t> field_indices;
            std::size_t field_index = 0;
            for(auto&& member : source.rtti_->history.layout(source.source_, context))
            {
                member.visit([&](auto&& declaration)
                {
                    using T = typename std::remove_cvref_t<decltype(declaration)>::value_type;
                    constexpr auto size = sizeof(std::remove_extent_t<T>);
                    constexpr auto alignment = alignof(std::remove_extent_t<T>);
                    const auto count = [&] -> std::size_t
                    {
                        if constexpr(std::is_unbounded_array_v<T>) return declaration.count;
                        else return 1;
                    }();
                    if(declaration.name.empty()) context.report(history_field_empty_name{ field_index });
                    const auto found = std::ranges::find(layout.fields, declaration.name, &detail::compiled_history_field::name);
                    const bool duplicate = found != layout.fields.end();
                    if(duplicate) context.report(history_field_duplicate_name{ declaration.name,
                        field_indices[static_cast<std::size_t>(found - layout.fields.begin())], field_index });
                    constexpr auto maximum = std::numeric_limits<std::size_t>::max();
                    auto offset = layout.size;
                    bool overflow = offset > maximum - (alignment - 1);
                    if(not overflow)
                    {
                        offset = (offset + alignment - 1) & ~(alignment - 1);
                        overflow = count > (maximum - offset) / size;
                    }
                    if(overflow) context.report(history_field_layout_overflow{ declaration.name, field_index, count, size, alignment, layout.size });
                    if(not duplicate)
                    {
                        field_indices.push_back(field_index);
                        layout.fields.push_back({ std::move(declaration.name), history_field_key<T>{ overflow ? 0 : offset,
                            overflow && std::is_unbounded_array_v<T> ? 0 : count } });
                        if(not overflow) layout.size = offset + size * count;
                    }
                });
                ++field_index;
            }
        }
        for(std::size_t index = 0; index != history_layouts_.size(); ++index)
        {
            auto& layout = history_layouts_[index];
            constexpr auto alignment = alignof(std::max_align_t);
            constexpr auto maximum = std::numeric_limits<std::size_t>::max();
            const bool alignment_overflow = history_size_ > maximum - (alignment - 1);
            const auto offset = alignment_overflow ? 0 : (history_size_ + alignment - 1) & ~(alignment - 1);
            if(alignment_overflow || layout.size > maximum - offset)
            {
                errors.push_back({ { .stage = compile_stage::history_layout,
                    .source = { definition_category::history_summary, std::string{ summaries[index].bucket->names[index] } } },
                    history_storage_layout_overflow{ history_size_, layout.size, alignment } });
                layout.offset = 0;
            }
            else
            {
                layout.offset = offset;
                history_size_ = offset + layout.size;
            }
        }
    }

    detail::compile_definitions definition_library::prepare_definitions(const definition_source_library& sources, const issued_id_map& ids)
    {
        detail::compile_definitions result;
        []<std::size_t... I>(std::index_sequence<I...>, auto&& fn)
        {
            (fn.template operator()<detail::definition_categories[I]>(), ...);
        }(std::make_index_sequence<detail::definition_categories.size()>{}, [&]<definition_category TCategory>
        {
            auto& definitions = std::get<static_cast<std::size_t>(TCategory)>(result);
            auto& bucket = bucket_for<TCategory>();
            const auto count = ids.definition_count<TCategory>();
            definitions.reserve(count);
            bucket.names.resize(count);
            bucket.data.resize(count);
            bucket.tag_words.resize(count * (tag_count() / 64 + (tag_count() % 64 != 0)));
            for(const auto& entry : sources.bucket_for<TCategory>().entries)
            {
                if(not ids.has<TCategory>(entry.name)) continue;
                const auto id = ids.get_id<TCategory>(entry.name);
                definitions.push_back({ &entry.source, id, &entry.declarations, &bucket });
                bucket.names[id.value()] = entry.name;
                for(const auto name : entry.declarations.tags)
                {
                    const auto tag = ids.get_tag_id(name);
                    bucket.tag_word(id.value(), tag) |= std::uint64_t{ 1 } << (tag.value() % 64);
                }
            }
            if constexpr(TCategory == definition_category::skill || TCategory == definition_category::attachment)
            {
                auto& flags = TCategory == definition_category::skill ? skill_flags_ : attachment_skill_flags_;
                flags.resize(count);
                constexpr std::pair<std::string_view, skill_flag_bits> skill_tags[]{
                    { "normal_attack", skill_flag_bits::normal_attack },
                    { "elemental_skill", skill_flag_bits::elemental_skill },
                    { "elemental_burst", skill_flag_bits::elemental_burst },
                    { "always_charged", skill_flag_bits::charged_attack },
                    { "always_plunging", skill_flag_bits::plunging_attack }
                };
                for(const auto& [name, bit] : skill_tags)
                {
                    if(not ids.has_tag(name)) continue;
                    const auto tag = ids.get_tag_id(name);
                    for(std::size_t i = 0; i != count; ++i)
                        if(has_tag(definition_id<TCategory>{ i }, tag)) flags[i].set(bit);
                }
            }
            std::ranges::sort(definitions, {}, [](const auto& definition) { return definition.id.value(); });
            if constexpr(detail::definition_views<TCategory>::size() != 0)
            {
                detail::definition_views<TCategory>::each([&]<class TView>
                {
                    if constexpr(subscribed_events<std::remove_cvref_t<TView>::category>::size() != 0)
                    {
                        auto& handles = std::get<detail::definition_views<TCategory>::template index_of<TView>()>(bucket.handle_fns);
                        subscribed_events<std::remove_cvref_t<TView>::category>::each([&]<class TEvent>
                        {
                            auto& functions = std::get<subscribed_events<std::remove_cvref_t<TView>::category>::template index_of<TEvent>()>(handles);
                            functions.reserve(count);
                            for(const auto& definition : definitions)
                                functions.push_back(definition.source->template get_handle_fn<TView, TEvent>());
                        });
                    }
                });
            }
            if constexpr(supported_queries<TCategory>::size() != 0)
            {
                supported_queries<TCategory>::each([&]<class TQuery>
                {
                    constexpr auto index = supported_queries<TCategory>::template index_of<TQuery>();
                    auto& queries = std::get<index>(bucket.queries);
                    queries.reserve(count);
                    for(auto& definition : definitions)
                    {
                        const auto query_fn = definition.source->template get_query_fn<TQuery>();
                        if constexpr(std::is_empty_v<TQuery>)
                            std::get<index>(definition.static_queries) = query_fn;
                        else
                            queries.push_back(query_fn);
                    }
                });
            }
            if constexpr((TCategory == definition_category::history_summary))
            {
                for(auto& definition : definitions) definition.history = &history_handlers_;
                history_subscribed_events::each([&]<class TEvent>
                {
                    constexpr auto index = history_subscribed_events::template index_of<TEvent>();
                    auto& handlers = std::get<index>(history_handlers_);
                    for(const auto& definition : definitions)
                    {
                        const auto& source = *definition.source;
                        if(const auto handler = std::get<index>(source.rtti_->history.handles)(source.source_))
                            handlers.push_back({ static_cast<std::size_t>(definition.id.value()), handler });
                    }
                });
            }
        });
        return result;
    }

    void definition_library::complete_dynamic_queries()
    {
        []<std::size_t... I>(std::index_sequence<I...>, auto&& fn)
        {
            (fn.template operator()<detail::definition_categories[I]>(), ...);
        }(std::make_index_sequence<detail::definition_categories.size()>{}, [&]<definition_category TCategory>
        {
            if constexpr(supported_queries<TCategory>::size() != 0)
            {
                supported_queries<TCategory>::each([&]<class TQuery>
                {
                    if constexpr(not std::is_empty_v<TQuery>)
                    {
                        auto& queries = std::get<supported_queries<TCategory>::template index_of<TQuery>()>(
                            bucket_for<TCategory>().queries);
                        for(auto& query : queries)
                            if(not query) query = detail::default_query<TQuery>;
                    }
                });
            }
        });
    }

    normal_effect definition_compile_context::compile_effect(std::span<const any_command> commands, event_category category)
    {
        normal_effect result{ program_.size() };
        detail::program_writer writer{ program_ };
        const auto index = input_records_.effects.size();
#ifndef NDEBUG
        result.library_identity_ = input_records_.library_identity;
        result.debug_index_ = index;
#endif
        input_records_.effects.push_back({ source_, effect_count_, program_.size(), input_records_.inputs.size(), 0 });
        if(category != event_category::immediate) writer.write(detail::execute_fn{ detail::begin_effect });
        const auto inputs_count =
            detail::append_commands(writer, commands, mode_, *this, program_kind::effect, errors_,
                { compile_stage::program, program_kind::effect, source_, effect_count_++ }, input_records_, category
            );
        input_records_.effects[index].inputs_count = inputs_count;
        if(std::ranges::none_of(commands, [](const any_command& command)
            { return command.holds<return_response>(); }))
            detail::compile_effect_return(writer, return_response{ return_response::null }, category);
        return result;
    }

    std::expected<definition_compile_result, std::vector<compile_error>> definition_library::compile(
        const definition_source_library& sources, const reaction_definition_names& basics,
        std::span<const any_command> initialization_program, std::span<const any_command> round_program, const compile_options& options)
    {
        std::vector<source_preparation_error> preparation_errors;
        sources.resolve_selection({}, basics, preparation_errors);
        return compile_prepared(sources, basics,
            sources.make_issued_id_map(sources.make_full_selection(), options.public_tags),
            initialization_program, round_program, options, std::move(preparation_errors));
    }

    std::expected<definition_compile_result, std::vector<compile_error>> definition_library::compile(
        const definition_source_library& sources, const reaction_definition_names& basics,
        const definition_selection& selection, std::span<const any_command> initialization_program,
        std::span<const any_command> round_program, const compile_options& options)
    {
        std::vector<source_preparation_error> preparation_errors;
        auto ids = sources.make_issued_id_map(sources.resolve_selection(selection, basics, preparation_errors), options.public_tags);
        return compile_prepared(sources, basics, std::move(ids),
            initialization_program, round_program, options, std::move(preparation_errors));
    }

    std::expected<definition_compile_result, std::vector<compile_error>> definition_library::compile_prepared(
        const definition_source_library& sources, const reaction_definition_names& basics,
        issued_id_map id_map, std::span<const any_command> initialization_program, std::span<const any_command> round_program,
        const compile_options& options, std::vector<source_preparation_error> preparation_errors)
    {
        using result_type = std::expected<definition_compile_result, std::vector<compile_error>>;
        std::vector<compile_error> errors;
        using reason = invalid_compile_option::reason;
        if(options.mode != compile_mode::normal && options.mode != compile_mode::observed)
            errors.push_back({ { compile_stage::options }, invalid_compile_option{ reason::invalid_mode } });
        if(options.reaction_owner != reaction_ownership::opponent_of_target && options.reaction_owner != reaction_ownership::source)
            errors.push_back({ { compile_stage::options }, invalid_compile_option{ reason::invalid_reaction_owner } });
        if(!options.settlement)
            errors.push_back({ { compile_stage::options }, invalid_compile_option{ reason::null_settlement } });
        if(options.simultaneous_defeat != simultaneous_defeat_rule::both_loss
            && options.simultaneous_defeat != simultaneous_defeat_rule::first_defeated_loses)
            errors.push_back({ { compile_stage::options }, invalid_compile_option{ reason::invalid_simultaneous_defeat } });
        if(options.dying != dying_order::first_hit && options.dying != dying_order::lethal_hit)
            errors.push_back({ { compile_stage::options }, invalid_compile_option{ reason::invalid_dying_order } });
        for(auto& error : preparation_errors)
            std::visit([&](auto&& reason) { errors.push_back({ { compile_stage::source_selection }, std::move(reason) }); }, error);
        if(not errors.empty()) return result_type{ std::unexpected{ std::move(errors) } };
        definition_library library{ id_map, basics, options };
        const auto mode = options.mode;
        detail::effect_input_records input_records;
#ifndef NDEBUG
        input_records.library_identity = library.debug_library_identity_;
#endif
        const auto definitions = library.prepare_definitions(sources, id_map);
        library.prepare_history_layouts(definitions, id_map, mode, errors, input_records);
        const detail::definition_source_declarations root_declarations{};
        definition_compile_context context{ id_map, definitions, library.default_reactions_, library.program_, root_declarations,
            mode, library.history_layouts_, {}, true, errors, compile_stage::program, {}, input_records
        };
        detail::program_writer writer{ library.program_ };
        detail::append_commands(writer, initialization_program, mode,
            context, program_kind::initialization, errors, { compile_stage::program, program_kind::initialization, {}, 0 }, input_records
        );
        const detail::execution_position round_start = writer.position();
        detail::compile(writer, detail::round_program_begin{}, mode);
        const detail::execution_position round_entry = writer.position();
        detail::append_commands(writer, round_program, mode,
            context, program_kind::round, errors, { compile_stage::program, program_kind::round, {}, 0 }, input_records
        );
        detail::compile(writer, detail::round_program_repeat{ round_start, round_entry }, mode);
        []<std::size_t... I>(std::index_sequence<I...>, auto&& fn)
        {
            (fn.template operator()<detail::definition_categories[I]>(), ...);
        }(std::make_index_sequence<detail::definition_categories.size()>{}, [&]<definition_category TCategory>
        {
            for(const auto& definition : std::get<static_cast<std::size_t>(TCategory)>(definitions))
                library.compile_source(definition, id_map, definitions, mode, errors, input_records);
        });
        if(not errors.empty()) return result_type{ std::unexpected{ std::move(errors) } };
#ifndef NDEBUG
        library.input_markers_ = std::move(input_records.inputs);
        library.debug_effects_ = std::move(input_records.effects);
#endif
        library.complete_dynamic_queries();
        detail::finalize_program(library.program_);
        return result_type{ definition_compile_result{ .library = std::move(library), .id_map = std::move(id_map) } };
    }

}
