[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **after_damage**

# givm::after_damage

定义于头文件 `<givm/definition.hpp>`

每段对每个受伤角色发送一次伤害后通知。同一结算域内，在同一个结算点处理的各段共享该角色的伤害汇总。通知次数和击倒归属按段确定，响应读取通知时的牌桌。

## 成员对象

所有成员只读。

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `source` | `const damage_source_id` | 本次结算对该目标首次记录的伤害来源 |
| `target` | `const character_id` | 受伤角色 |
| `value` | `const std::uint32_t` | 本次结算对该目标的最终伤害值之和，饱和至 `UINT32_MAX` |
| `type` | `const damage_type_mask` | 这些伤害的类型集合 |
| `flags` | `const damage_flags` | 这些伤害的属性按位或 |
| `first_flags` | `const damage_flags` | `source` 对应的首击属性 |
| `reaction` | `const elemental_reaction_mask` | 这些伤害触发的反应槽位集合 |
| `defeated` | `const bool` | 该目标是否在本段收尾时被确认击倒 |
| `first_swirlable_element` | `const element` | 首次冰、水、火或雷元素伤害的元素 |
| `first_swirled_element` | `const element` | 首次触发扩散时被扩散的元素 |
| `first_swirled_element_by_character_or_summon` | `const element` | 首次由角色、技能、造成角色技能伤害的附属或召唤物触发扩散时被扩散的元素 |

最终伤害为 0 的命中也参与汇总。即使首击伤害为 0，后续命中或击倒也不改变 `source` 和 `first_flags`。判断首击的技能归属可用 [`skill_damage_character(event.source, event.first_flags)`](damage_source_id.md#技能伤害归属)。`flags` 中的 `skill_damage` 可能来自后续命中。[`end_segment`](../commands/end_segment.md) 保留汇总，[`settle`](../commands/settle.md) 完成后重新累计。独立结算域各自汇总。

三个元素字段分别按本次结算中该目标的命中顺序取第一个符合条件的值，跨段共享，没有符合条件的命中时为 `element::none`。判断扩散来源时使用触发该次扩散的命中来源。例如先由卡牌扩散水，随后由召唤物扩散火，则 `first_swirled_element` 为 `element::hydro`，`first_swirled_element_by_character_or_summon` 为 `element::pyro`。

以 `event.type[damage_type::pyro]` 或 `event.reaction[elemental_reaction::melt]` 判断集合成员。同一反应槽位出现多次也只占一位。需要逐次处理反应时，订阅 [`after_elemental_reaction`](after_elemental_reaction.md)。

每段先处理混合和入手通知，再依次通知本段未击倒、已击倒的目标。两组内都按本段首次受伤顺序处理。已击倒目标的通知前先完成附属清理，逐个发送 [`this_character_defeated`](this_character_defeated.md) 及离场通知。即使角色在通知前已复苏，本段的 `defeated` 仍为 `true`。

## 示例

假设同一目标剩余 4 点生命，第一段受到 1 点冰伤，第二段受到 3 点火伤（含融化加伤）。两段在同一结算点处理且对局继续。两次 `after_damage` 的 `value` 均为 4，`first_swirlable_element` 均为 `element::cryo`，`reaction` 均含融化，只有第二次的 `defeated` 为 `true`。实际发生的这一次融化只产生一次 `after_elemental_reaction`。

```cpp
#include <print>
#include <givm/givm.hpp>

int main()
{
    givm::after_damage event{
        .source = givm::character_id{ givm::player_id{ 0 }, 0 },
        .target = givm::character_id{ givm::player_id{ 1 }, 0 },
        .value = 3, .type = givm::damage_type::physical, .flags = {} };
    std::println("结算伤害: {}", event.value);
    std::println("物理伤害: {}", event.type[givm::damage_type::physical]);
}
```

输出

```text
结算伤害: 3
物理伤害: true
```

## 参阅

| | |
| --- | --- |
| [`deal_damage`](../commands/deal_damage.md) | 伤害结算命令 |
