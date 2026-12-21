#ifndef GIVM_DEFINITION_COMMANDS_ATTACHMENT_TARGET_HPP
#define GIVM_DEFINITION_COMMANDS_ATTACHMENT_TARGET_HPP

#include <utility>
#include <variant>

#include "../../table.hpp"
#include "../../enums/equipment_type.hpp"
#include "../character_target.hpp"

namespace givm
{
    struct equipment_target
    {
        character_id character;
        equipment_type type;
    };

    class attachment_target
    {
    public:
        constexpr attachment_target() noexcept = default;
        constexpr attachment_target(attachment_id id) noexcept : value_{ id } {}
        constexpr attachment_target(equipment_target target) noexcept : value_{ target } {}

        constexpr const attachment_id* absolute() const noexcept
        {
            return std::get_if<attachment_id>(&value_);
        }

        constexpr const equipment_target* equipment() const noexcept
        {
            return std::get_if<equipment_target>(&value_);
        }

        constexpr optional_attachment_id resolve(const table& table) const
        {
            if(const auto* id = absolute()) return *id;
            const auto& target = *equipment();
            const auto character = table[target.character];
            if(not character.has(target.type)) return nullptr;
            return character.get(target.type).id();
        }

    private:
        std::variant<attachment_id, equipment_target> value_;
    };

    class attachment_selector
    {
    public:
        constexpr attachment_selector() noexcept = default;
        constexpr attachment_selector(optional_attachment_definition_id id) noexcept : value_{ id } {}
        constexpr attachment_selector(attachment_definition_id id) noexcept : value_{ optional_attachment_definition_id{ id } } {}
        constexpr attachment_selector(equipment_type type) noexcept : value_{ type } {}

        constexpr const optional_attachment_definition_id* definition() const noexcept
        {
            return std::get_if<optional_attachment_definition_id>(&value_);
        }

        constexpr const equipment_type* equipment() const noexcept
        {
            return std::get_if<equipment_type>(&value_);
        }

        template<class F>
        constexpr decltype(auto) visit(F&& fn) const
        {
            return std::visit(std::forward<F>(fn), value_);
        }

    private:
        std::variant<optional_attachment_definition_id, equipment_type> value_;
    };

    struct relative_attachment_target
    {
        relative_character_target character{};
        attachment_selector selector{};

        constexpr optional_attachment_id resolve(const table& table, player_id self) const
        {
            const auto id = character_target{ character }.resolve(table, self);
            if(not id) return nullptr;
            if(const auto* type = selector.equipment())
                return attachment_target{ equipment_target{ *id, *type } }.resolve(table);
            const auto definition = *selector.definition();
            if(definition)
                for(const auto attachment : table[*id].attachments())
                    if(attachment.definition_id() == *definition) return attachment.id();
            return nullptr;
        }

        constexpr optional_attachment_id resolve(const auto& context) const
        {
            return resolve(context.table(), context.entity().player().id());
        }
    };
}

#endif
