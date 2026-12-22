[givm](../../reference.md) / [牌桌](../table.md) / **player_state**

# givm::player_state

定义于头文件 `<givm/table.hpp>`

```cpp
struct player_state;
```

一位玩家在对局中的状态，包括持有的骰子、出战角色及当前支援区和召唤区容量。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `dice` | [`dice_counts`](../enums/dice_counts.md) | 玩家持有的各类元素骰 |
| `active_character` | [`optional_character_id`](optional_entity_id.md) | 出战角色的 ID；没有出战角色时为空 |
| `hand_limit` | `std::uint32_t` | 该玩家的手牌上限，默认 10 |
| `support_limit` | `std::uint32_t` | 该玩家当前可容纳的支援数量上限，默认 4 |
| `summon_limit` | `std::uint32_t` | 该玩家当前可容纳的召唤物数量上限，默认 4 |
| `can_charge` | `bool` | 本次行动的普通攻击可否按骰数视为重击，默认 false |
| `plunging` | [`plunging_status`](../enums/plunging_status.md) | 下落攻击资格，默认 `none` |
| `skip_action` | `bool` | 下次轮到该玩家时是否[跳过行动](../definition/commands/skip_action.md)，默认 false |

两位玩家分别拥有自己的 `summon_limit`。上限只限制新召唤物的创建；若当前上限低于已有召唤物数量，已有召唤物仍然保留。同定义召唤物仍会收到重复召唤请求，详见 [summon](../definition/commands/summon.md)。

两位玩家也分别拥有自己的 `support_limit`。[`add_support`](../definition/commands/add_support.md) 按执行时的有效支援数量判断是否仍有空位；降低上限不会移除已有支援。

抽牌按执行时的 `hand_limit` 接收手牌；超出的牌离开牌库，但不触发舍弃事件。降低上限不会移除已有手牌。

## 示例

```cpp
#include <print>

#include <givm/givm.hpp>

int main()
{
    givm::player_state value{};
    value.dice[givm::elemental_dice::omni] = 2;
    std::println("骰子总数: {}", value.dice.total());
    std::println("已有出战角色: {}", value.active_character.has_value());
    std::println("召唤物上限: {}", value.summon_limit);
}
```

输出

```text
骰子总数: 2
已有出战角色: false
召唤物上限: 4
```

每次 [`before_action`](../definition/events/before_action.md) 的响应全部结束后，当前行动玩家按此时的骰子总数更新 `can_charge`。偶数（含零）为真。行动支付或效果改变骰子数量时不重算。出战变更和角色技能使用分别更新 [`plunging`](../enums/plunging_status.md)，重击与下落攻击可以同时成立。
