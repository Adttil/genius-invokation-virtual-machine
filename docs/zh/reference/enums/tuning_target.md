[givm](../../reference.md) / [枚举值](../enums.md) / **tuning_target**

# givm::tuning_target

定义于头文件 `<givm/enums/tuning_target.hpp>`

```cpp
enum class tuning_target : std::uint8_t
{
    cryo, hydro, pyro, electro, geo, dendro, anemo, omni, active_character
};
```

一张手牌用于元素调和时，决定要将骰子转换成哪种元素。[卡牌状态](../table/card_state.md)默认使用 `active_character`，也可以指定固定的元素或万能元素。

## 枚举项

| | |
| --- | --- |
| `cryo` | 冰元素 |
| `hydro` | 水元素 |
| `pyro` | 火元素 |
| `electro` | 雷元素 |
| `geo` | 岩元素 |
| `dendro` | 草元素 |
| `anemo` | 风元素 |
| `omni` | 万能元素 |
| `active_character` | 调和时出战角色的自身元素 |

## 注意

[选骰检查](../executor/execution_view/action_selection/elemental_tuning_dice_validate.md)使用手牌当时的调和目标。选择 `omni` 时可将出战角色同元素的基础骰转换为万能骰。选骰后，[调和修饰事件](../definition/events/elemental_tuning_modification.md)的 `to` 已是具体的 [`elemental_dice`](elemental_dice.md)，响应可继续修改这次转换的结果。
