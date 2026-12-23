[givm](../../../../reference.md) / [执行](../../../executor.md) / [execution_view<action_selection>](../action_selection.md) / **elemental_tuning_dice_validate**

# givm::execution_view<execution_state::action_selection0>::elemental_tuning_dice_validate

定义于头文件 `<givm/runtime.hpp>`

```cpp
constexpr elemental_tuning_dice_validation elemental_tuning_dice_validate(const table& card_table, std::size_t card_index, elemental_dice from) const noexcept(/* Release 为 true，Debug 为 false */);
```

检查一枚指定元素的骰子能否用于元素调和。按所选手牌的 [`state().tuning_target`](../../../enums/tuning_target.md) 确定目标。`active_character` 表示采用出战角色的自身元素。

## 参数

| | |
| --- | --- |
| `card_table` | 当前行动发生的牌桌。 |
| `card_index` | 当前行动候选中的手牌下标。 |
| `from` | 选择转换的骰子元素。 |

## 返回值

返回 `elemental_tuning_dice_validation`。按以下顺序检查，首次失败立即返回：

| 枚举值 | 含义 |
| --- | --- |
| `invalid_element` | 传入值不属于 `elemental_dice` 的有效枚举项。 |
| `omni_not_allowed` | 选择的是万能骰。 |
| `missing_character_element` | 调和目标为 `tuning_target::active_character` 且出战角色的自身元素为 `element::none`。 |
| `same_element` | 选择的骰子与调和目标元素相同。 |
| `insufficient_dice` | 当前玩家没有这种元素骰。 |
| `valid` | 所有检查通过。 |

## 注意

Debug 下，视图不属于当前现场或已经失效时抛出 [`execution_view_error`](../../execution_view_error.md)；Release 保持 `noexcept` 且不检查这些条件。

该检查与卡牌许可检查相互独立，不提交行动。修饰事件可以改变最终转换结果，但不放宽这里的选骰条件。
