#ifndef GIVM_DEFINITION_SOURCE_VIEW_HPP
#define GIVM_DEFINITION_SOURCE_VIEW_HPP

#include <any>
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include "effect.hpp"
#include "events.hpp"
#include "subscribed_events.hpp"
#include "supported_queries.hpp"
#include "definition_categories.hpp"
#include "history_summary.hpp"

namespace givm
{
    class definition_compile_context;
    class definition_library;
    template<class TEntity, event_category Category = event_category::normal>
    class handle_context;

    using definition_data = std::any;

    template<class TEntity, class TEvent>
    using handle_fn_t = std::conditional_t<TEvent::category == event_category::preview,
        effect<TEvent::category> (*)(const definition_data&, TEvent&, handle_context<TEntity, TEvent::category>&),
        effect<TEvent::category> (*)(const definition_data&, TEvent&, handle_context<TEntity, TEvent::category>&, std::uint32_t)>;

}

namespace givm::detail
{
    template<class TEvent>
    using history_handle_fn_t = void (*)(const definition_data&, history_summary_state,
        const TEvent&, const table&, const definition_library&);

    template<class... TEvents>
    using history_handle_getters = std::tuple<history_handle_fn_t<TEvents>(*)(const void*)...>;

    struct history_source_functions
    {
        history_summary_layout(*layout)(const void*, const definition_compile_context&);
        history_subscribed_events::apply<history_handle_getters> handles;
    };

    template<class TQuery>
    using query_fn_t = TQuery::result_t (*)(const definition_data&, const TQuery&);

    template<class TQuery>
    inline TQuery::result_t default_query(const definition_data&, const TQuery& query)
    {
        static_assert(std::same_as<decltype(query_default(query)), typename TQuery::result_t>);
        return query_default(query);
    }

    using definition_dependency_lists =
        std::array<std::vector<std::string_view>, detail::definition_categories.size()>;

    struct definition_source_declarations
    {
        std::vector<std::string_view> tags;
        definition_dependency_lists dependencies;
    };

    template<class TItems>
    std::vector<std::string_view> collect_definition_strings(TItems&& items)
    {
        std::vector<std::string_view> result;
        for(auto&& item : items)
        {
            result.emplace_back(std::string_view{ item });
        }
        return result;
    }

    template<class TSource>
    constexpr decltype(auto) definition_tags(const TSource& source)
    {
        if constexpr(requires { source.tags(); })
        {
            return source.tags();
        }
        else
        {
            return std::array<std::string_view, 0>{};
        }
    }

    template<definition_category TCategory, class TSource>
    constexpr decltype(auto) definition_dependencies(const TSource& source)
    {
        if constexpr((TCategory == definition_category::card))
        {
            if constexpr(requires { source.card_dependencies(); }) return source.card_dependencies();
            else return std::array<std::string_view, 0>{};
        }
        else if constexpr((TCategory == definition_category::card_status))
        {
            if constexpr(requires { source.status_dependencies(); }) return source.status_dependencies();
            else return std::array<std::string_view, 0>{};
        }
        else if constexpr((TCategory == definition_category::support))
        {
            if constexpr(requires { source.support_dependencies(); }) return source.support_dependencies();
            else return std::array<std::string_view, 0>{};
        }
        else if constexpr((TCategory == definition_category::summon))
        {
            if constexpr(requires { source.summon_dependencies(); }) return source.summon_dependencies();
            else return std::array<std::string_view, 0>{};
        }
        else if constexpr((TCategory == definition_category::combat_status))
        {
            if constexpr(requires { source.combat_status_dependencies(); })
                return source.combat_status_dependencies();
            else return std::array<std::string_view, 0>{};
        }
        else if constexpr((TCategory == definition_category::character))
        {
            if constexpr(requires { source.character_dependencies(); }) return source.character_dependencies();
            else return std::array<std::string_view, 0>{};
        }
        else if constexpr((TCategory == definition_category::skill))
        {
            if constexpr(requires { source.skill_dependencies(); }) return source.skill_dependencies();
            else return std::array<std::string_view, 0>{};
        }
        else if constexpr((TCategory == definition_category::history_summary))
        {
            if constexpr(requires { source.history_summary_dependencies(); })
                return source.history_summary_dependencies();
            else return std::array<std::string_view, 0>{};
        }
        else if constexpr((TCategory == definition_category::reaction))
        {
            if constexpr(requires { source.reaction_dependencies(); }) return source.reaction_dependencies();
            else return std::array<std::string_view, 0>{};
        }
        else if constexpr(TCategory == definition_category::routine)
        {
            if constexpr(requires { source.routine_dependencies(); }) return source.routine_dependencies();
            else return std::array<std::string_view, 0>{};
        }
        else
        {
            static_assert((TCategory == definition_category::attachment));
            if constexpr(requires { source.attachment_dependencies(); })
                return source.attachment_dependencies();
            else return std::array<std::string_view, 0>{};
        }
    }

    template<class TSource>
    using definition_for_source_t = std::remove_cvref_t<decltype(
        std::declval<const TSource&>().compile(std::declval<definition_compile_context&>())
    )>;

    template<class TSource>
    inline constexpr bool is_dynamic_source = []
    {
        if constexpr(requires { TSource::is_dynamic; })
        {
            static_assert(std::same_as<std::remove_cv_t<decltype(TSource::is_dynamic)>, bool>);
            return TSource::is_dynamic;
        }
        else
        {
            return false;
        }
    }();
}

namespace givm
{
    template<definition_category TCategory>
    class definition_source_view
    {
    public:
        template<class TSource>
            requires (TSource::category == TCategory)
        constexpr definition_source_view(const TSource& source)
        : source_{ &source }, rtti_{ &rtti_for<TSource> }
        {}

        std::string_view name() const
        {
            return rtti_->name(source_);
        }

        std::vector<std::string_view> tags() const
        {
            return rtti_->tags(source_);
        }

        template<definition_category TDependencyCategory>
        std::vector<std::string_view> dependencies() const
        {
            return rtti_->dependencies[static_cast<std::size_t>(TDependencyCategory)](source_);
        }

    private:
        template<class TView, class TEvent>
        using handle_fn_getter_t = handle_fn_t<TView, TEvent> (*)(const void*);

        template<class TView, class TSequence>
        struct handle_fn_getter_tuple_for_view_impl;

        template<class TView, std::size_t... I>
        struct handle_fn_getter_tuple_for_view_impl<TView, std::index_sequence<I...>>
        {
            using type = std::tuple<
                handle_fn_getter_t<TView, typename subscribed_events<std::remove_cvref_t<TView>::category>::template type_at<I>>...
            >;
        };

        template<class TView>
        using handle_fn_getter_tuple_for_view_t = typename handle_fn_getter_tuple_for_view_impl<
            TView,
            std::make_index_sequence<subscribed_events<std::remove_cvref_t<TView>::category>::size()>
        >::type;

        template<class TSequence>
        struct handle_fn_getter_tuple_impl;

        template<std::size_t... I>
        struct handle_fn_getter_tuple_impl<std::index_sequence<I...>>
        {
            using type = std::tuple<
                handle_fn_getter_tuple_for_view_t<typename detail::definition_views<TCategory>::template type_at<I>>...
            >;
        };

        using handle_fn_getter_tuple_t = typename handle_fn_getter_tuple_impl<
            std::make_index_sequence<detail::definition_views<TCategory>::size()>
        >::type;

        template<class TQuery>
        using query_fn_getter_t = detail::query_fn_t<TQuery> (*)(const void*);

        template<class... TQueries>
        using query_fn_getter_tuple_for = std::tuple<query_fn_getter_t<TQueries>...>;

        using query_fn_getter_tuple_t = supported_queries<TCategory>::template apply<query_fn_getter_tuple_for>;

        struct rtti_t
        {
            std::string_view(*name)(const void*);
            std::vector<std::string_view>(*tags)(const void*);
            std::array<std::vector<std::string_view>(*)(const void*), detail::definition_categories.size()> dependencies;
            definition_data(*compile)(const void*, definition_compile_context&);
            handle_fn_getter_tuple_t handle_fn_getters;
#ifdef _MSC_VER
            [[msvc::no_unique_address]]
#else
            [[no_unique_address]]
#endif
            query_fn_getter_tuple_t query_fn_getters;
#ifdef _MSC_VER
            [[msvc::no_unique_address]]
#else
            [[no_unique_address]]
#endif
            std::conditional_t<(TCategory == definition_category::history_summary),
                detail::history_source_functions, std::tuple<>> history;
        };

        definition_data compile(definition_compile_context& context) const
        {
            return rtti_->compile(source_, context);
        }

        detail::definition_source_declarations declarations() const
        {
            detail::definition_source_declarations result{
                .tags = tags()
            };
            [&]<std::size_t... I>(std::index_sequence<I...>)
            {
                ((result.dependencies[I] =
                    rtti_->dependencies[I](source_)), ...);
            }(std::make_index_sequence<detail::definition_categories.size()>{});
            return result;
        }

        template<class TView, class TEvent>
        handle_fn_t<TView, TEvent> get_handle_fn() const
        {
            const auto getter = std::get<subscribed_events<std::remove_cvref_t<TView>::category>::template index_of<TEvent>()>(
                std::get<detail::definition_views<TCategory>::template index_of<TView>()>(
                    rtti_->handle_fn_getters
                )
            );
            return getter(source_);
        }

        template<class TSource>
        static constexpr rtti_t make_rtti()
        {
            return {
                .name = +[](const void* source)
                {
                    return static_cast<const TSource*>(source)->name();
                },
                .tags = +[](const void* source)
                {
                    return detail::collect_definition_strings(
                        detail::definition_tags(*static_cast<const TSource*>(source))
                    );
                },
                .dependencies = make_dependencies<TSource>(
                    std::make_index_sequence<detail::definition_categories.size()>{}
                ),
                .compile = +[](const void* source, definition_compile_context& context)
                {
                    using result_type = decltype(static_cast<const TSource*>(source)->compile(context));
                    static_assert(not std::is_reference_v<result_type>);
                    static_assert(not std::is_void_v<result_type>);
                    return definition_data{ static_cast<const TSource*>(source)->compile(context) };
                },
                .handle_fn_getters = make_handle_fn_getters<TSource>(
                    std::make_index_sequence<detail::definition_views<TCategory>::size()>{}
                ),
                .query_fn_getters = make_query_fn_getters<TSource>(
                    std::make_index_sequence<supported_queries<TCategory>::size()>{}
                ),
                .history = make_history_functions<TSource>()
            };
        }

        template<class TSource, class TEvent>
        static detail::history_handle_fn_t<TEvent> make_history_handle(const TSource& source)
        {
            if constexpr(detail::is_dynamic_source<TSource>)
            {
                static_assert(requires { { source.template can_handle<TEvent>() } -> std::same_as<bool>; },
                    "dynamic history source must provide can_handle<Event>() returning bool for every subscribed event");
                if(not source.template can_handle<TEvent>()) return nullptr;
            }
            using definition_type = detail::definition_for_source_t<TSource>;
            if constexpr(requires(const definition_type& definition, history_summary_state state,
                const TEvent& event, const table& card_table, const definition_library& library)
            {
                TSource::handle(definition, state, event, card_table, library);
            })
            {
                static_assert(std::same_as<decltype(TSource::handle(std::declval<const definition_type&>(),
                    std::declval<history_summary_state>(), std::declval<const TEvent&>(),
                    std::declval<const table&>(), std::declval<const definition_library&>())), void>,
                    "history source handle must return void");
                return +[](const definition_data& data, history_summary_state state,
                    const TEvent& event, const table& card_table, const definition_library& library)
                {
                    TSource::handle(std::any_cast<const definition_type&>(data), state, event, card_table, library);
                };
            }
            else
            {
                static_assert(not detail::is_dynamic_source<TSource>,
                    "dynamic history source must provide handle(definition, state, event, table, library) for every subscribed event, even when can_handle returns false");
                return nullptr;
            }
        }

        template<class TSource>
        static constexpr auto make_history_functions()
        {
            if constexpr(not (TCategory == definition_category::history_summary)) return std::tuple<>{};
            else
            {
                return detail::history_source_functions{
                    .layout = +[](const void* source, const definition_compile_context& context)
                    {
                        return history_summary_layout{ static_cast<const TSource*>(source)->layout(context) };
                    },
                    .handles = []<class... TEvents>(type_list<TEvents...>)
                    {
                        return detail::history_handle_getters<TEvents...>{
                            (+[](const void* source)
                            {
                                return make_history_handle<TSource, TEvents>(*static_cast<const TSource*>(source));
                            })...
                        };
                    }(typename history_subscribed_events::template apply<type_list>{})
                };
            }
        }

        template<class TSource>
        static constexpr rtti_t rtti_for = make_rtti<TSource>();

        template<class TQuery>
        detail::query_fn_t<TQuery> get_query_fn() const
        {
            const auto getter = std::get<supported_queries<TCategory>::template index_of<TQuery>()>(
                rtti_->query_fn_getters
            );
            return getter(source_);
        }

        template<class TSource, std::size_t... I>
        static constexpr query_fn_getter_tuple_t make_query_fn_getters(std::index_sequence<I...>)
        {
            return {
                (+[](const void* source)
                {
                    using query_type = typename supported_queries<TCategory>::template type_at<I>;
                    return make_query_fn<TSource, query_type>(*static_cast<const TSource*>(source));
                })...
            };
        }

        template<class TSource, class TQuery>
        static detail::query_fn_t<TQuery> make_query_fn(const TSource& source)
        {
            if constexpr(detail::is_dynamic_source<TSource>)
            {
                static_assert(requires { { source.template can_query<TQuery>() } -> std::same_as<bool>; },
                    "dynamic source must provide can_query<Query>() returning bool for every supported query");
                if(not source.template can_query<TQuery>())
                {
                    return nullptr;
                }
            }

            using definition_type = detail::definition_for_source_t<TSource>;
            if constexpr(requires(const definition_type& definition, const TQuery& query)
            {
                TSource::query(definition, query);
            })
            {
                static_assert(std::same_as<decltype(TSource::query(
                    std::declval<const definition_type&>(), std::declval<const TQuery&>()
                )), typename TQuery::result_t>, "source query must return Query::result_t exactly");
                return +[](const definition_data& data, const TQuery& query) -> TQuery::result_t
                {
                    return TSource::query(std::any_cast<const definition_type&>(data), query);
                };
            }
            else
            {
                static_assert(not detail::is_dynamic_source<TSource>,
                    "dynamic source must provide query(definition, query) for every supported query, even when can_query returns false");
                return nullptr;
            }
        }

        template<class TSource, std::size_t... I>
        static constexpr auto make_dependencies(std::index_sequence<I...>)
        {
            return std::array<std::vector<std::string_view>(*)(const void*), detail::definition_categories.size()>{
                (+[](const void* source)
                {
                    constexpr auto dependency_category = static_cast<definition_category>(I);
                    return detail::collect_definition_strings(
                        detail::definition_dependencies<dependency_category>(
                            *static_cast<const TSource*>(source)
                        )
                    );
                })...
            };
        }

        template<class TSource, std::size_t... I>
        static constexpr handle_fn_getter_tuple_t make_handle_fn_getters(std::index_sequence<I...>)
        {
            return {
                make_handle_fn_getters_for_view<
                    TSource,
                    typename detail::definition_views<TCategory>::template type_at<I>
                >()...
            };
        }

        template<class TSource, class TView, std::size_t... I>
        static constexpr handle_fn_getter_tuple_for_view_t<TView> make_handle_fn_getters_for_view(
            std::index_sequence<I...>
        )
        {
            return {
                make_handle_fn_getter<
                    TSource,
                    TView,
                    typename subscribed_events<std::remove_cvref_t<TView>::category>::template type_at<I>
                >()...
            };
        }

        template<class TSource, class TView>
        static constexpr handle_fn_getter_tuple_for_view_t<TView> make_handle_fn_getters_for_view()
        {
            return make_handle_fn_getters_for_view<TSource, TView>(
                std::make_index_sequence<subscribed_events<std::remove_cvref_t<TView>::category>::size()>{}
            );
        }

        template<class TSource, class TView, class TEvent>
        static constexpr handle_fn_getter_t<TView, TEvent> make_handle_fn_getter()
        {
            return +[](const void* source)
            {
                return make_handle_fn<TSource, TView, TEvent>(*static_cast<const TSource*>(source));
            };
        }

        template<class TSource, class TView, class TEvent>
        static handle_fn_t<TView, TEvent> make_handle_fn(const TSource& source)
        {
            if constexpr(detail::is_dynamic_source<TSource>)
            {
                static_assert(requires { { source.template can_handle<std::remove_cvref_t<TView>::category, TEvent>() } -> std::same_as<bool>; },
                    "dynamic source must provide can_handle<Entity, Event>() returning bool for every subscribed view/event pair");
                if(not source.template can_handle<std::remove_cvref_t<TView>::category, TEvent>())
                {
                    return nullptr;
                }
            }

            using definition_type = detail::definition_for_source_t<TSource>;
            using context_type = handle_context<TView, TEvent::category>;
            using effect_type = effect<TEvent::category>;
            if constexpr(TEvent::category == event_category::preview)
            {
                if constexpr(requires(const definition_type& definition, TEvent& event, context_type& context)
                    { TSource::handle(definition, event, context); })
                {
                    static_assert(std::same_as<decltype(TSource::handle(std::declval<const definition_type&>(),
                        std::declval<TEvent&>(), std::declval<context_type&>())), effect_type>,
                        "source handle must return the effect matching the event category");
                    return +[](const definition_data& data, TEvent& event, context_type& context)
                    {
                        return TSource::handle(std::any_cast<const definition_type&>(data), event, context);
                    };
                }
                else
                {
                    static_assert(not detail::is_dynamic_source<TSource>,
                        "dynamic source must provide handle(definition, event, context) for every preview event");
                    return nullptr;
                }
            }
            else
            {
                if constexpr(requires(const definition_type& definition, TEvent& event, context_type& context,
                    std::uint32_t response_index) { TSource::handle(definition, event, context, response_index); })
                {
                    static_assert(std::same_as<decltype(TSource::handle(std::declval<const definition_type&>(),
                        std::declval<TEvent&>(), std::declval<context_type&>(), std::declval<std::uint32_t>())), effect_type>,
                        "source handle must return the effect matching the event category");
                    return +[](const definition_data& data, TEvent& event, context_type& context, std::uint32_t response_index)
                    {
                        return TSource::handle(std::any_cast<const definition_type&>(data), event, context, response_index);
                    };
                }
                else
                {
                    static_assert(not detail::is_dynamic_source<TSource>,
                        "dynamic source must provide handle(definition, event, context, response_index) for every normal or immediate event");
                    return nullptr;
                }
            }
        }

        const void* source_;
        const rtti_t* rtti_;

        friend class definition_library;
        friend class definition_source_library;
    };
}

#endif
