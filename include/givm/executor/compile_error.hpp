#ifndef GIVM_EXECUTOR_COMPILE_ERROR_HPP
#define GIVM_EXECUTOR_COMPILE_ERROR_HPP

#include <string>
#include <variant>
#include <vector>

#include "../definition_common.hpp"
#include "history_access_error.hpp"
#include "effect_input_error.hpp"

namespace givm
{
    enum class program_kind { initialization, round, effect, null };
    enum class compile_stage { source_selection, history_layout, definition, program, options };

    struct compile_location
    {
        compile_stage stage;
        program_kind program = program_kind::null;
        definition_name source;
        optional_index program_index;
        optional_index command_index;
    };

    struct invalid_compile_option
    {
        enum class reason { invalid_mode, invalid_reaction_owner, null_settlement, invalid_simultaneous_defeat, invalid_dying_order };
        reason cause;
    };

    struct definition_resolution_error
    {
        enum class reason { undeclared_dependency, not_found };
        definition_name definition;
        reason cause;
    };

    struct history_field_empty_name { std::size_t field_index; };
    struct history_field_duplicate_name
    {
        std::string field;
        std::size_t first_index;
        std::size_t repeated_index;
    };
    struct history_field_layout_overflow
    {
        std::string field;
        std::size_t field_index;
        std::size_t count;
        std::size_t element_size;
        std::size_t alignment;
        std::size_t preceding_size;
    };
    struct history_storage_layout_overflow
    {
        std::size_t preceding_size;
        std::size_t summary_size;
        std::size_t alignment;
    };
    struct history_field_access_error
    {
        enum class reason { layouts_unavailable, no_current_summary };
        std::string summary;
        std::string field;
        reason cause;
    };

    struct fixed_effect_input_error
    {
        effect_input_error_reason reason;
    };

    inline std::string error_string(const fixed_effect_input_error& error)
    {
        return "fixed effect input: " + std::visit([](const auto& reason) { return error_string(reason); }, error.reason);
    }

    struct effect_command_not_allowed
    {
        event_category category;
        std::string_view command;
    };

    inline std::string error_string(const effect_command_not_allowed& error)
    {
        return std::string{ error.command } + ": cannot split or settle an immediate effect";
    }

    namespace detail
    {
        using command_error_types = decltype([]<class... T>(type_list<T...>)
        {
            return type_list_cat<decltype([]
            {
                if constexpr(requires { typename T::error_type; })
                    return type_list<typename T::error_type>{};
                else
                    return type_list<>{};
            }())...>{};
        }(command_types{}));
        using common_compile_error_types = type_list<source_conflict, source_missing_dependency, source_selection_error,
            definition_resolution_error, definition_metadata_error, history_field_empty_name, history_field_duplicate_name,
            history_field_layout_overflow, history_storage_layout_overflow, history_field_access_error,
            history_field_not_found, history_field_type_mismatch, fixed_effect_input_error, effect_command_not_allowed,
            invalid_compile_option>;
    }

    using compile_error_reason = type_list_cat<detail::common_compile_error_types, detail::command_error_types>::apply<std::variant>;
    struct compile_error
    {
        compile_location location;
        compile_error_reason reason;
    };

    inline std::string error_string(const invalid_compile_option& error)
    {
        using reason = invalid_compile_option::reason;
        switch(error.cause)
        {
        case reason::invalid_mode: return "mode must be normal or observed";
        case reason::invalid_reaction_owner: return "reaction_owner must be opponent_of_target or source";
        case reason::null_settlement: return "settlement must not be null";
        case reason::invalid_simultaneous_defeat: return "simultaneous_defeat must be both_loss or first_defeated_loses";
        case reason::invalid_dying_order: return "dying must be first_hit or lethal_hit";
        }
        return {};
    }
    inline std::string error_string(const definition_resolution_error& error)
    {
        return std::string{ error.cause == definition_resolution_error::reason::undeclared_dependency
            ? "undeclared dependency: " : "definition not found: " } + detail::source_definition_name_text(error.definition);
    }
    inline std::string error_string(const history_field_empty_name& error)
    {
        return "empty history field name at field[" + std::to_string(error.field_index) + "]";
    }
    inline std::string error_string(const history_field_duplicate_name& error)
    {
        return "duplicate history field \"" + error.field + "\": field[" + std::to_string(error.first_index)
            + "] and field[" + std::to_string(error.repeated_index) + "]";
    }
    inline std::string error_string(const history_field_layout_overflow& error)
    {
        return "history field layout overflow: field[" + std::to_string(error.field_index) + "] \"" + error.field
            + "\", count=" + std::to_string(error.count) + ", element_size=" + std::to_string(error.element_size)
            + ", alignment=" + std::to_string(error.alignment) + ", preceding_size=" + std::to_string(error.preceding_size);
    }
    inline std::string error_string(const history_storage_layout_overflow& error)
    {
        return "history storage layout overflow: preceding_size=" + std::to_string(error.preceding_size)
            + ", summary_size=" + std::to_string(error.summary_size) + ", alignment=" + std::to_string(error.alignment);
    }
    inline std::string error_string(const history_field_access_error& error)
    {
        return std::string{ error.cause == history_field_access_error::reason::layouts_unavailable
            ? "history layouts unavailable: " : "no current history summary: " } + error.summary + "." + error.field;
    }
    inline std::string error_string(const compile_error& error)
    {
        constexpr std::string_view stages[]{ "source selection", "history layout", "definition compilation",
            "program compilation", "compile options" };
        std::string result{ stages[static_cast<std::size_t>(error.location.stage)] };
        if(error.location.source) result += ": " + detail::source_definition_name_text(error.location.source);
        if(error.location.program != program_kind::null)
        {
            constexpr std::string_view kinds[]{ "initialization", "round", "effect" };
            result += "; ";
            result += kinds[static_cast<std::size_t>(error.location.program)];
        }
        if(error.location.program_index) result += " program[" + std::to_string(*error.location.program_index) + "]";
        if(error.location.command_index) result += " command[" + std::to_string(*error.location.command_index) + "]";
        result += ": ";
        result += std::visit([](const auto& reason) { return error_string(reason); }, error.reason);
        return result;
    }

    inline std::string error_string(const std::vector<compile_error>& errors)
    {
        std::string result;
        for(const auto& error : errors)
        {
            if(not result.empty()) result += '\n';
            result += error_string(error);
        }
        return result;
    }
}

#endif
