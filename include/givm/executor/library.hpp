#ifndef GIVM_EXECUTOR_LIBRARY_HPP
#define GIVM_EXECUTOR_LIBRARY_HPP

#include <algorithm>
#include <array>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "compile_options.hpp"
#include "effect_input_error.hpp"
#include "history_access_error.hpp"
#include "../definition_common.hpp"
#include "../enums/equipment_type.hpp"
#include "../utils/stack.hpp"

#include "../macro_define.hpp"

namespace givm::detail
{
    using default_reaction_ids = std::array<definition_id<definition_category::reaction>, elemental_reaction_count>;

    template<class TView>
    struct definition_handle_vectors
    {
        template<class... TEvents>
        using tuple_for = std::tuple<std::vector<handle_fn_t<TView, TEvents>>...>;

        using type = subscribed_events<std::remove_cvref_t<TView>::category>::template apply<tuple_for>;
    };

    template<class... TViews>
    using definition_handle_groups = std::tuple<typename definition_handle_vectors<TViews>::type...>;

    template<class... TQueries>
    using definition_query_vectors = std::tuple<std::vector<std::conditional_t<
        std::is_empty_v<TQueries>, typename TQueries::result_t, query_fn_t<TQueries>>>...>;

    template<definition_category TCategory>
    struct definition_bucket
    {
        std::vector<std::string_view> names;
        std::vector<definition_data> data;
        // Each row holds one 64-tag chunk for all definitions of this category.
        std::vector<std::uint64_t> tag_words;
        detail::definition_views<TCategory>::template apply<definition_handle_groups> handle_fns;
#ifdef _MSC_VER
        [[msvc::no_unique_address]]
#else
        [[no_unique_address]]
#endif
        typename supported_queries<TCategory>::template apply<definition_query_vectors> queries;

        auto& tag_word(this auto& self, std::size_t index, tag_id tag) noexcept
        {
            return self.tag_words[tag.value() / 64 * self.names.size() + index];
        }
    };

    template<auto... TCategories>
    using definition_bucket_tuple = std::tuple<definition_bucket<TCategories>...>;

    template<class TEvent>
    struct history_handler
    {
        std::size_t index;
        history_handle_fn_t<TEvent> function;
    };

    template<class... TEvents>
    using history_handler_lists = std::tuple<std::vector<history_handler<TEvents>>...>;

    using definition_history_handlers = history_subscribed_events::apply<history_handler_lists>;


    template<definition_category TCategory>
    struct compile_definition;

    template<auto... TCategories>
    using compile_definition_vectors = std::tuple<std::vector<compile_definition<TCategories>>...>;

    using compile_definitions = typename decltype([]<std::size_t... I>(std::index_sequence<I...>)
        {
            return std::type_identity<compile_definition_vectors<detail::definition_categories[I]...>>{};
        }(std::make_index_sequence<detail::definition_categories.size()>{}))::type;

    struct compiled_history_field
    {
        std::string name;
        dynamic_history_field field;
    };

    struct compiled_history_summary
    {
        std::size_t offset{};
        std::size_t size{};
        std::vector<compiled_history_field> fields;

        const dynamic_history_field* find(std::string_view name) const noexcept
        {
            const auto found = std::ranges::find(fields, name, &compiled_history_field::name);
            return found == fields.end() ? nullptr : &found->field;
        }
    };

    struct response_return
    {
        optional_player_id previous_player;
        execution_position position;
        std::uint32_t result = return_response::null;
    };

    template<class T>
    concept command_sequence = std::ranges::input_range<T>
        || requires { std::tuple_size<std::remove_cvref_t<T>>::value; };

    template<class TCommand>
    inline any_command make_any_command(TCommand&& command)
    {
        if constexpr(std::constructible_from<any_command, TCommand>)
            return any_command{ std::forward<TCommand>(command) };
        else
            return std::visit([](auto&& value) -> any_command
            {
                return any_command{ std::forward<decltype(value)>(value) };
            }, std::forward<TCommand>(command));
    }

    template<command_sequence TSequence>
    inline auto make_command_sequence(TSequence&& commands)
    {
        if constexpr(std::convertible_to<TSequence, std::span<const any_command>>)
            return std::span<const any_command>{ commands };
        else if constexpr(std::ranges::input_range<TSequence>)
        {
            std::vector<any_command> result;
            if constexpr(std::ranges::sized_range<TSequence>) result.reserve(std::ranges::size(commands));
            for(auto&& command : commands)
                result.push_back(make_any_command(std::forward<decltype(command)>(command)));
            return result;
        }
        else
            return [&]<std::size_t... I>(std::index_sequence<I...>)
            {
                using std::get;
                return std::array<any_command, sizeof...(I)>{ make_any_command(get<I>(std::forward<TSequence>(commands)))... };
            }(std::make_index_sequence<std::tuple_size_v<std::remove_cvref_t<TSequence>>>{});
    }

}

namespace givm
{
    class definition_source_library;
    class reaction_definition_names;
    struct compile_error;
    struct definition_compile_result;

    class definition_library
    {
        friend class executor;
        friend class detail::execution_context;

    public:
        definition_library(const definition_library& other)
        : program_{ other.program_ }, settlement_{ other.settlement_ }, reaction_owner_{ other.reaction_owner_ },
          simultaneous_defeat_{ other.simultaneous_defeat_ }, dying_{ other.dying_ },
#ifndef NDEBUG
          input_markers_{ other.input_markers_ }, debug_effects_{ other.debug_effects_ }, debug_library_identity_{ other.debug_library_identity_ },
#endif
          tag_names_{ other.tag_names_ }, public_tag_count_{ other.public_tag_count_ },
          equipment_tags_{ other.equipment_tags_ }, skill_flags_{ other.skill_flags_ },
          attachment_skill_flags_{ other.attachment_skill_flags_ },
          hidden_skill_tag_{ other.hidden_skill_tag_ }, normal_as_plunging_tag_{ other.normal_as_plunging_tag_ },
          preparing_skill_tag_{ other.preparing_skill_tag_ }, control_tag_{ other.control_tag_ },
          control_immunity_tag_{ other.control_immunity_tag_ },
          remove_at_zero_usages_tag_{ other.remove_at_zero_usages_tag_ }, default_reactions_{ other.default_reactions_ },
          buckets_{ other.buckets_ },
          history_layouts_{ other.history_layouts_ }, history_size_{ other.history_size_ },
          history_handlers_{ other.history_handlers_ }
        {
            detail::finalize_program(program_);
        }

        definition_library(definition_library&&) noexcept = default;

        definition_library& operator=(const definition_library& other)
        {
            if(this != &other)
            {
                auto replacement = other;
                *this = std::move(replacement);
            }
            return *this;
        }

        definition_library& operator=(definition_library&&) noexcept = default;
        ~definition_library() = default;

        settlement_fn settlement() const noexcept { return settlement_; }
        reaction_ownership reaction_owner() const noexcept { return reaction_owner_; }
        simultaneous_defeat_rule simultaneous_defeat() const noexcept { return simultaneous_defeat_; }
        dying_order dying() const noexcept { return dying_; }

        template<definition_category T>
        std::size_t definition_count() const noexcept { return bucket_for<T>().data.size(); }
        std::size_t tag_count() const noexcept { return tag_names_.size(); }
        std::size_t public_tag_count() const noexcept { return public_tag_count_; }

        tag_mask_view public_tags(hidden_hand_card_view card) const noexcept
        {
            return public_tags(card.card_.definition_id());
        }

        template<definition_category Category>
        tag_mask_view public_tags(definition_id<Category> id) const noexcept
        {
            const auto& bucket = bucket_for<Category>();
            const auto* words = public_tag_count_ == 0 ? nullptr : bucket.tag_words.data() + id.value();
            return tag_mask_view{ words, public_tag_count_, bucket.names.size() };
        }

        definition_id<definition_category::reaction> default_reaction_id(elemental_reaction slot) const noexcept
        {
            GIVM_ASSERT(slot != elemental_reaction::none);
            return default_reactions_[static_cast<std::size_t>(slot) - 1];
        }


        template<definition_category TDefinitionType>
        class definition_view
        {
        public:
            definition_id<TDefinitionType> id() const
            {
                return id_;
            }

            std::string_view name() const
            {
                return library_->name(id_);
            }

            givm::equipment_type equipment_type() const noexcept requires (TDefinitionType == definition_category::attachment)
            {
                return library_->equipment_type(id_);
            }

            bool has_tag(tag_id tag) const
            {
                return library_->has_tag(id_, tag);
            }

            bool has_all_tags(std::span<const tag_id> tags) const
            {
                return library_->has_all_tags(id_, tags);
            }

            bool has_any_tag(std::span<const tag_id> tags) const
            {
                return library_->has_any_tag(id_, tags);
            }

            bool matches_tags(
                std::span<const tag_id> required_tags,
                std::span<const tag_id> excluded_tags = {}
            ) const
            {
                return library_->matches_tags(id_, required_tags, excluded_tags);
            }

            template<class TEvent, entity_category Entity>
            bool can_handle() const noexcept
            {
                return library_->template can_handle<TEvent, Entity>(id_);
            }

            template<class TQuery>
            TQuery::result_t query(const TQuery& parameters) const
            {
                return library_->query(id_, parameters);
            }

            template<class TEvent, class TView>
            requires (TEvent::category != event_category::preview)
            effect<TEvent::category> handle(
                TEvent& event,
                handle_context<TView, TEvent::category>& context,
                std::uint32_t response_index = 0
            ) const
            {
                return library_->template handle<TEvent>(
                    id_, event, context, response_index
                );
            }

            template<class TEvent, class TView>
            requires (TEvent::category == event_category::preview)
            preview_effect handle(TEvent& event, handle_context<TView, event_category::preview>& context) const
            {
                return library_->template handle<TEvent>(id_, event, context);
            }

        private:
            friend class definition_library;

            definition_view(const definition_library& library, definition_id<TDefinitionType> id)
            : library_{ &library }, id_{ id }
            {}

            const definition_library* library_;
            definition_id<TDefinitionType> id_;
        };

        template<definition_category TDefinitionType>
        definition_view<TDefinitionType> operator[](definition_id<TDefinitionType> id) const
        {
            return { *this, id };
        }

        friend void load_deck(
            table& card_table, const definition_library& library,
            const linked_deck& first_deck, const linked_deck& second_deck
        )
        {
            library.load_deck(card_table, player_id{ 0 }, first_deck);
            library.load_deck(card_table, player_id{ 1 }, second_deck);
        }

    private:
        detail::default_reaction_ids deck_reactions(const linked_deck& deck) const
        {
            auto reactions = default_reactions_;
            for(std::size_t character = 0; character != deck.characters.size(); ++character)
            {
                const auto definition = (*this)[deck.characters[character]];
                for(std::size_t index = 0; index != reactions.size(); ++index)
                {
                    const auto slot = static_cast<elemental_reaction>(index + 1);
                    const auto replacement = definition.query(character_reaction_override{ slot });
                    if(not replacement) continue;
                    reactions[index] = replacement.get<definition_category::reaction>();
                }
            }
            return reactions;
        }

        void load_deck(table& card_table, player_id player, const linked_deck& deck) const
        {
            auto& writable_table = static_cast<detail::unrestricted_table&>(card_table);
            writable_table.load_deck(player, deck, deck_reactions(deck));
            for(const auto card : writable_table[player].deck_cards())
            {
                card.state() = (*this)[card.definition_id()].query(card_initial_state{});
            }
            for(const auto character : writable_table[player].characters())
            {
                const auto definition = (*this)[character.definition_id()];
                auto state = definition.query(character_initial_state{});
                state.position = character.state().position;
                character.state() = state;
                for(std::size_t skill_index = 0; ; ++skill_index)
                {
                    const auto skill = definition.query(character_initial_skill{ skill_index });
                    if(not skill)
                    {
                        break;
                    }
                    character.add(skill.get<definition_category::skill>(), {});
                }
            }
        }

        static constexpr detail::execution_position entry() noexcept
        {
            return detail::entry_position;
        }

    public:
        dynamic_history_value history_field(definition_id<definition_category::history_summary> id, std::string_view name) const
        {
#ifndef NDEBUG
            if(id.value() >= history_layouts_.size())
                throw history_access_error{ definition_metadata_error{ definition_category::history_summary, id.value(), history_layouts_.size() } };
#endif
            const auto& layout = history_layouts_[id.value()];
            const auto* field = layout.find(name);
#ifndef NDEBUG
            if(not field) throw history_access_error{ history_field_not_found{ std::string{ this->name(id) }, std::string{ name } } };
#endif
            return field->visit([&](auto key) -> dynamic_history_value
            {
                return history_value_key<typename decltype(key)::value_type>{ key.offset() + layout.offset, key.count() };
            });
        }

        template<class T>
        history_value_key<T> history_field(definition_id<definition_category::history_summary> id, std::string_view name) const
        {
            const auto field = history_field(id, name);
            const auto* key = field.get_if<T>();
#ifndef NDEBUG
            if(not key) throw history_access_error{ history_field_type_mismatch{ std::string{ this->name(id) }, std::string{ name },
                detail::history_type_name<T>(), field.visit([](auto value) { return detail::history_type_name<typename decltype(value)::value_type>(); }) } };
#endif
            return *key;
        }

        template<definition_category TDefinitionType>
        std::string_view name(definition_id<TDefinitionType> id) const
        {
            return bucket_for<TDefinitionType>().names[id.value()];
        }

        std::string_view tag_name(tag_id id) const
        {
            return tag_names_[id.value()];
        }

        givm::equipment_type equipment_type(definition_id<definition_category::attachment> id) const noexcept
        {
            for(size_t index = 0; index != equipment_tags_.size(); ++index)
            {
                if(equipment_tags_[index] && has_tag(id, equipment_tags_[index].get()))
                {
                    return static_cast<givm::equipment_type>(index);
                }
            }
            return givm::equipment_type::none;
        }

        template<definition_category Category>
        requires (Category == definition_category::skill || Category == definition_category::attachment)
        givm::skill_flags skill_flags(definition_id<Category> id) const noexcept
        {
            if constexpr(Category == definition_category::skill) return skill_flags_[id.value()];
            else return attachment_skill_flags_[id.value()];
        }

        bool is_hidden_skill(skill_definition_id id) const noexcept
        {
            return hidden_skill_tag_ && has_tag(id, *hidden_skill_tag_);
        }

        bool is_preparing_skill(attachment_definition_id id) const noexcept
        {
            return preparing_skill_tag_ && has_tag(id, *preparing_skill_tag_);
        }

        template<class T>
        requires (std::same_as<T, skill_view> || std::same_as<T, attachment_view>)
        givm::skill_flags using_skill_flags(T source) const noexcept
        {
            return attack_flags(source.player(), skill_flags(source.definition_id()), false);
        }

        givm::skill_flags using_skill_flags(player_view player, skill_definition_id definition) const noexcept
        {
            return attack_flags(player, skill_flags(definition), false);
        }

        givm::skill_flags used_skill_flags(const skill_used& event, const table& table) const noexcept
        {
            return attack_flags(table[event.skill.character_id().player_id()], skill_flags(event.definition_id), true);
        }

        bool is_control(definition_id<definition_category::attachment> id) const noexcept
        {
            return control_tag_ && has_tag(id, control_tag_.get());
        }

        bool remove_at_zero_usages(definition_id<definition_category::summon> id) const noexcept
        {
            return remove_at_zero_usages_tag_ && has_tag(id, remove_at_zero_usages_tag_.get());
        }

        bool is_controlled(character_view character) const noexcept
        {
            if(not control_tag_) return false;
            for(const auto attachment : character.attachments())
                if(has_tag(attachment.definition_id(), control_tag_.get())) return true;
            return false;
        }

        bool is_control_immune(character_view character) const noexcept
        {
            if(not control_immunity_tag_) return false;
            for(const auto attachment : character.attachments())
                if(has_tag(attachment.definition_id(), control_immunity_tag_.get())) return true;
            return false;
        }

        template<definition_category TDefinitionType>
        bool has_tag(definition_id<TDefinitionType> id, tag_id tag) const
        {
            assert(tag.value() < tag_count());
            const auto word = bucket_for<TDefinitionType>().tag_word(id.value(), tag);
            return (word & (std::uint64_t{ 1 } << (tag.value() % 64))) != 0;
        }

        template<definition_category TDefinitionType>
        bool has_all_tags(definition_id<TDefinitionType> id, std::span<const tag_id> tags) const
        {
            for(auto tag : tags) if(not has_tag(id, tag)) return false;
            return true;
        }

        template<definition_category TDefinitionType>
        bool has_any_tag(definition_id<TDefinitionType> id, std::span<const tag_id> tags) const
        {
            for(auto tag : tags) if(has_tag(id, tag)) return true;
            return false;
        }

        template<definition_category TDefinitionType>
        bool matches_tags(
            definition_id<TDefinitionType> id,
            std::span<const tag_id> required_tags,
            std::span<const tag_id> excluded_tags = {}
        ) const
        {
            return has_all_tags(id, required_tags) && not has_any_tag(id, excluded_tags);
        }

        template<class TEvent, entity_category Entity, definition_category TDefinitionType>
        bool can_handle(definition_id<TDefinitionType> id) const noexcept
        {
            if constexpr(detail::response_definition_category<Entity> != TDefinitionType) return false;
            else return get_handle_fn<TEvent, entity_view<Entity>>(id) != nullptr;
        }

        template<definition_category TDefinitionType, class TQuery>
        TQuery::result_t query(definition_id<TDefinitionType> id, const TQuery& parameters) const
        {
            const auto& bucket = bucket_for<TDefinitionType>();
            const auto& queries =
                std::get<supported_queries<TDefinitionType>::template index_of<TQuery>()>(bucket.queries);
            if constexpr(std::is_empty_v<TQuery>)
            {
                return queries[id.value()];
            }
            else
            {
                return queries[id.value()](bucket.data[id.value()], parameters);
            }
        }

        template<class TEvent, definition_category TDefinitionType, class TView>
        requires (TEvent::category != event_category::preview)
        effect<TEvent::category> handle(
            definition_id<TDefinitionType> id,
            TEvent& event,
            handle_context<TView, TEvent::category>& context,
            std::uint32_t response_index = 0
        ) const
        {
            const auto& bucket = bucket_for<TDefinitionType>();
            const size_t index = id.value();
            const auto handle_fn = get_handle_fn<TEvent, TView>(id);
            const auto result = handle_fn(bucket.data[index], event, context, response_index);
#ifndef NDEBUG
            context.invoker_.validate_return(result);
#endif
            return result;
        }

        template<class TEvent, definition_category TDefinitionType, class TView>
        requires (TEvent::category == event_category::preview)
        preview_effect handle(definition_id<TDefinitionType> id, TEvent& event,
            handle_context<TView, event_category::preview>& context) const
        {
            const auto& bucket = bucket_for<TDefinitionType>();
            const auto result = get_handle_fn<TEvent, TView>(id)(bucket.data[id.value()], event, context);
#ifndef NDEBUG
            context.invoker_.validate_return(result);
#endif
            return result;
        }

    private:

        definition_library(const issued_id_map& id_map, const reaction_definition_names& basics, const compile_options& options);

        template<definition_category TDefinitionType>
        static consteval size_t index_of()
        {
            return static_cast<std::size_t>(TDefinitionType);
        }

        template<definition_category TDefinitionType>
        decltype(auto) bucket_for(this auto& self)
        {
            return (std::get<index_of<TDefinitionType>()>(self.buckets_));
        }

        void initialize_history(table& card_table) const
        {
            auto& writable = static_cast<detail::unrestricted_table&>(card_table);
            writable.reset_history(history_size_);
            record_history(history_summary_initialization{}, writable);
        }

    public:
        template<class TEvent>
        void record_history(const TEvent& event, detail::unrestricted_table& card_table) const
        {
            if constexpr(requires { history_subscribed_events::template index_of<TEvent>(); })
            {
                const auto& handlers = std::get<history_subscribed_events::template index_of<TEvent>()>(
                    history_handlers_);
                const auto& definitions = bucket_for<definition_category::history_summary>().data;
                for(const auto& handler : handlers)
                {
                    const auto& layout = history_layouts_[handler.index];
                    handler.function(definitions[handler.index], card_table.history_summary(layout.offset, layout.size),
                        event, static_cast<const table&>(card_table), *this);
                }
            }
        }

    private:
        template<class TEvent, class TView, definition_category TDefinitionType>
        handle_fn_t<TView, TEvent> get_handle_fn(definition_id<TDefinitionType> id) const noexcept
        {
            const auto& bucket = bucket_for<TDefinitionType>();
            return std::get<subscribed_events<std::remove_cvref_t<TView>::category>::template index_of<TEvent>()>(
                std::get<detail::definition_views<TDefinitionType>::template index_of<TView>()>(bucket.handle_fns)
            )[id.value()];
        }

        template<definition_category TDefinitionType>
        void compile_source(
            const detail::compile_definition<TDefinitionType>& definition,
            const issued_id_map& id_map,
            const detail::compile_definitions& definitions,
            compile_mode mode,
            std::vector<compile_error>& errors,
            detail::effect_input_records& input_records
        );

        void prepare_history_layouts(const detail::compile_definitions& definitions, const issued_id_map& ids, compile_mode mode,
            std::vector<compile_error>& errors, detail::effect_input_records& input_records);

        detail::compile_definitions prepare_definitions(const definition_source_library& sources, const issued_id_map& ids);

        void complete_dynamic_queries();

    public:
        static std::expected<definition_compile_result, std::vector<compile_error>> compile(
            const definition_source_library& sources, const reaction_definition_names& basics,
            std::span<const any_command> initialization_program, std::span<const any_command> round_program, const compile_options& options);

        static std::expected<definition_compile_result, std::vector<compile_error>> compile(
            const definition_source_library& sources, const reaction_definition_names& basics,
            const std::array<std::span<const std::string_view>, detail::definition_categories.size()>& selection,
            std::span<const any_command> initialization_program, std::span<const any_command> round_program, const compile_options& options);

        template<detail::command_sequence TInitializationSequence, detail::command_sequence TRoundSequence>
        requires (not std::convertible_to<TInitializationSequence, std::span<const any_command>>
            || not std::convertible_to<TRoundSequence, std::span<const any_command>>)
        static auto compile(const definition_source_library& sources, const reaction_definition_names& basics,
            TInitializationSequence&& initialization_program, TRoundSequence&& round_program, const compile_options& options)
        {
            const auto initialization = detail::make_command_sequence(std::forward<TInitializationSequence>(initialization_program));
            const auto round = detail::make_command_sequence(std::forward<TRoundSequence>(round_program));
            return compile(sources, basics, std::span{ initialization }, std::span{ round }, options);
        }

        template<detail::command_sequence TInitializationSequence, detail::command_sequence TRoundSequence>
        requires (not std::convertible_to<TInitializationSequence, std::span<const any_command>>
            || not std::convertible_to<TRoundSequence, std::span<const any_command>>)
        static auto compile(const definition_source_library& sources, const reaction_definition_names& basics,
            const std::array<std::span<const std::string_view>, detail::definition_categories.size()>& selection,
            TInitializationSequence&& initialization_program,
            TRoundSequence&& round_program, const compile_options& options)
        {
            const auto initialization = detail::make_command_sequence(std::forward<TInitializationSequence>(initialization_program));
            const auto round = detail::make_command_sequence(std::forward<TRoundSequence>(round_program));
            return compile(sources, basics, selection, std::span{ initialization }, std::span{ round }, options);
        }

    private:
        givm::skill_flags attack_flags(player_view player, givm::skill_flags flags, bool after) const noexcept
        {
            if(not flags.contains(skill_flag_bits::normal_attack)) return flags;
            const auto& state = player.state();
            if(state.can_charge) flags.set(skill_flag_bits::charged_attack);
            if(after ? state.plunging == plunging_status::consumed
                     : state.plunging == plunging_status::eligible || state.plunging == plunging_status::consuming)
                flags.set(skill_flag_bits::plunging_attack);
            else if(normal_as_plunging_tag_ && state.active_character)
            {
                for(const auto attachment : player.table()[*state.active_character].attachments())
                    if(has_tag(attachment.definition_id(), *normal_as_plunging_tag_))
                    {
                        flags.set(skill_flag_bits::plunging_attack);
                        break;
                    }
            }
            return flags;
        }

        static std::expected<definition_compile_result, std::vector<compile_error>> compile_prepared(
            const definition_source_library& sources, const reaction_definition_names& basics, issued_id_map id_map,
            std::span<const any_command> initialization_program, std::span<const any_command> round_program,
            const compile_options& options, std::vector<source_preparation_error> preparation_errors);

    private:
        detail::program_bytes program_;
        settlement_fn settlement_;
        reaction_ownership reaction_owner_;
        simultaneous_defeat_rule simultaneous_defeat_;
        dying_order dying_;
#ifndef NDEBUG
        std::vector<detail::debug_input_requirement> input_markers_;
        std::vector<detail::debug_effect_info> debug_effects_;
        std::size_t debug_library_identity_ = detail::next_effect_library_identity.fetch_add(1, std::memory_order_relaxed);
#endif
        std::vector<std::string_view> tag_names_;
        std::size_t public_tag_count_ = 0;
        std::array<optional_tag_id, static_cast<size_t>(givm::equipment_type::none)> equipment_tags_{};
        std::vector<givm::skill_flags> skill_flags_;
        std::vector<givm::skill_flags> attachment_skill_flags_;
        optional_tag_id hidden_skill_tag_{};
        optional_tag_id normal_as_plunging_tag_{};
        optional_tag_id preparing_skill_tag_{};
        optional_tag_id control_tag_{};
        optional_tag_id control_immunity_tag_{};
        optional_tag_id remove_at_zero_usages_tag_{};
        detail::default_reaction_ids default_reactions_;
        decltype([]<std::size_t... I>(std::index_sequence<I...>)
        {
            return detail::definition_bucket_tuple<detail::definition_categories[I]...>{};
        }(std::make_index_sequence<detail::definition_categories.size()>{})) buckets_;
        std::vector<detail::compiled_history_summary> history_layouts_;
        std::size_t history_size_{};
        detail::definition_history_handlers history_handlers_;
    };


}

#include "../macro_undef.hpp"
#endif
