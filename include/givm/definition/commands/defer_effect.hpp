#ifndef GIVM_DEFINITION_COMMANDS_DEFER_EFFECT_HPP
#define GIVM_DEFINITION_COMMANDS_DEFER_EFFECT_HPP

#include <string>
#include "../effect_inputs.hpp"

namespace givm
{
    struct defer_effect_error
    {
        enum class reason { dynamic_input_in_root };
        reason cause;
    };

    inline std::string error_string(const defer_effect_error&)
    {
        return "defer_effect: cannot consume dynamic input in a root program";
    }

    struct defer_effect_input
    {
        normal_effect entry;
        effect_inputs inputs;
    };

    class fixed_defer_effect_input
    {
    public:
        fixed_defer_effect_input() noexcept = default;

        normal_effect entry() const noexcept { return entry_; }
        std::span<const unsigned char> bytes() const noexcept { return inputs_.bytes(); }

    private:
        normal_effect entry_;
        effect_inputs inputs_;
        std::vector<detail::effect_input_description> descriptions_;

        friend struct detail::effect_inputs_builder;
        friend class detail::effect_input_validator;
    };

    struct defer_effect
    {
        using error_type = defer_effect_error;
        using input_type = defer_effect_input;

        fixed_defer_effect_input input{};
    };
}

#endif
