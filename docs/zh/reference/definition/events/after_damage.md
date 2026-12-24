[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **after_damage**

# givm::after_damage

定义于头文件 `<givm/definition.hpp>`

结算点处理伤害时发送的只读通知。每条通知对应一个受伤角色，`hits` 保留构成这次通知的各次命中。响应读取通知时的牌桌。

## 成员对象

所有成员只读。

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `source` | `const damage_source_id` | 本次汇总中首次命中的来源 |
| `target` | `const character_id` | 受伤角色 |
| `value` | `const std::uint32_t` | 本次汇总中各次命中的最终伤害值之和，饱和至 `UINT32_MAX` |
| `type` | `const damage_type_mask` | 这些伤害的类型集合 |
| `flags` | `const damage_flags` | 这些伤害的属性按位或 |
| `reaction` | `const elemental_reaction_mask` | 这些伤害触发的反应槽位集合 |
| `defeated` | `const bool` | 本次通知是否承担一次确认击倒 |
| `first_flags` | `const damage_flags` | `source` 对应的首击属性 |
| `hits` | [`const damage_hits_view`](damage_hits_view.md) | 按汇总时给定的顺序排列的命中。内置规则保留登记顺序 |

`source` 和 `first_flags` 取自 `hits.front()`，即使首击伤害为零。判断首击的技能归属可用 [`skill_damage_character(event.source, event.first_flags)`](damage_source_id.md#技能伤害归属)。判断哪次扩散由召唤物引发时，应逐击检查同一条 [`damage_hit`](damage_hit.md) 的 `reaction` 和 `source`。汇总的 `flags` 或 `type` 可能包含其他命中的属性。

以 `event.type[damage_type::pyro]` 或 `event.reaction[elemental_reaction::melt]` 判断集合成员。同一反应槽位出现多次也只占一位。需要逐次处理反应时，订阅 [`after_elemental_reaction`](after_elemental_reaction.md)。

## 成员函数

| 名称 | 说明 |
| --- | --- |
| [`with_defeated`](after_damage/with_defeated.md) | 保留汇总和逐击记录，生成带有指定击倒结果的通知 |

## 汇总范围和击倒

[`official_settlement`](../../executor/settlement_fn.md) 每段对每个受伤角色通知一次。[`settle`](../commands/settle.md) 的 `damage` 决定同一角色在不同段中的通知是否共享汇总。另两种内置规则逐击通知，每条通知的 `hits` 都只有一项。独立结算域的命中互相隔离。

即使共享汇总，只有确认击倒的那一段才报告 `defeated`。逐击模式下，只有导致这次击倒的命中报告 `defeated`。后续复苏不改变已经确认的结果。判断本次通知能否触发击倒效果，应直接检查 `event.defeated`，因为共享的 `hits` 中可能包含另一段的击倒。

## 被击倒角色的响应

三种内置规则在选定响应者时，若 `event.defeated` 为真且目标仍未复苏，会将目标的技能、附属依次排在[全场广播](../events.md#全场广播)的常规响应者之前。轮到时已失效的技能或附属会被跳过。所有响应者都能读到本次更新后的伤害历史。

击倒不会自动移除角色附属。需要随角色被击倒而离场的附属，可以在响应中判断 `event.defeated && event.target == context.entity().character().id()`，执行自身效果并[移除自身](../commands/remove_attachment.md)。

## 示例

同一目标剩余 4 点生命，第一段受到 1 点冰伤，第二段受到 3 点火伤（含融化加伤）。两段在同一结算点处理且对局继续。

| 规则 | 第一次通知 | 第二次通知 |
| --- | --- | --- |
| 默认跨段汇总 | 4 点，两次命中，包含融化 | 4 点，两次命中，包含融化，击倒 |
| 按段汇总或逐击通知 | 1 点，一次命中，无反应 | 3 点，一次命中，包含融化，击倒 |

实际发生的这一次融化只登记一次 `after_elemental_reaction`。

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
