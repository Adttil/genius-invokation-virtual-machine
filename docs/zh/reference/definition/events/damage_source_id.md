[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **damage_source_id**

# givm::damage_source_id

定义于头文件 `<givm/definition.hpp>`

```cpp
using damage_source_id = variant_entity_id<entity_category::hand_card, entity_category::deck_card, entity_category::hand_card_status, entity_category::deck_card_status, entity_category::support, entity_category::summon, entity_category::combat_status, entity_category::character, entity_category::skill, entity_category::attachment>;
```

伤害的来源标识。它保留造成伤害的具体实体种类，便于区分角色、技能和场上效果造成的伤害。

牌堆牌的自身舍弃效果可以使用 `deck_card_id` 作为来源；该牌此时已离场，结算期间仍可读取其定义与状态。

## 技能伤害归属

```cpp
constexpr optional_character_id skill_damage_character(
    damage_source_id source, damage_flags flags) noexcept;
```

以同一次命中的来源和标志查询造成技能伤害的角色。有 `skill_damage` 标志时，角色来源返回自身，技能和附属来源返回所属角色。其他情况返回空值。命令输入或 [damage_preparation](damage_preparation.md) 的最终结果带有该标志时，来源必须是这三类之一。调试模式下会检查此约定。

例如准备中的附属直接造成角色技能伤害时，可将附属 ID 作为来源并设置 `skill_damage`。装备自身造成的非技能伤害则保留装备 ID 且不设置此位。对 [after_damage](after_damage.md) 的首击使用 `skill_damage_character(event.source, event.first_flags)`。

## 示例

```cpp
#include <print>
#include <variant>

#include <givm/givm.hpp>

int main()
{
    givm::damage_source_id source{ givm::character_id{ givm::player_id{ 0 }, 0  } };
    std::println("来源是角色: {}", source.template holds<givm::entity_category::character>());
}
```

输出

```text
来源是角色: true
```
