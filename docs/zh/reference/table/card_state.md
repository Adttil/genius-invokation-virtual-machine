[givm](../../reference.md) / [牌桌](../table.md) / **card_state**

# givm::card_state

定义于头文件 `<givm/table.hpp>`

```cpp
struct card_state
{
    action_cost_requirement cost{ .speed = action_speed::fast };
    bool elemental_tuning_allowed = true;
    bool effect_cancelled = false;
    givm::tuning_target tuning_target = givm::tuning_target::active_character;
    std::uint32_t count{};
};
```

一张卡牌自身的费用、效果取消标记、元素调和规则与计数。这些属性随卡牌保存在牌桌中；打出时的增减费另外计算，不会改写卡牌自身的费用。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `cost` | [`action_cost_requirement`](action_cost_requirement.md) | 卡牌自身的费用与行动速度，默认零骰子、零充能的快速行动 |
| `elemental_tuning_allowed` | `bool` | 是否允许将这张牌用于元素调和，默认 `true` |
| `effect_cancelled` | `bool` | 打出时 [`card_will_be_played`](../definition/events/card_will_be_played.md) 的取消标记初值 |
| `tuning_target` | [`givm::tuning_target`](../enums/tuning_target.md) | 元素调和的目标，默认 `active_character` 表示采用出战角色的自身元素。目标同时影响选骰和转换 |
| `count` | `std::uint32_t` | 这张牌自身的计数，可用 [`set_card_count`](../definition/commands/set_card_count.md) 设置。重算附属状态时保留，对手的隐藏手牌视图不公开此值 |

## 注意

初始属性由卡牌定义的 [`card_initial_state`](../definition/queries/card_initial_state.md) 给出。卡牌附属状态可通过 [`card_state_modification`](../definition/queries/card_state_modification.md) 修改这些属性；该查询只依赖定义和传入的卡牌、附属状态数据，不根据牌外的动态状态自动改变结果。

[更换卡牌定义](../definition/commands/set_card_definition.md)时，保留 `count`，其他属性从新定义的初始值和原有附属状态重新计算。抽牌、换牌等区域转移保留当前属性。整张牌离场时也保留最后的属性，后续事件在清理前仍可通过原 ID 读取。

出牌报价先复制 `cost`，再进行 [`cost_of_card`](../definition/events/cost_of_card.md) 广播。减少本次支付费用与改变卡牌自身费用是两种不同的效果。
