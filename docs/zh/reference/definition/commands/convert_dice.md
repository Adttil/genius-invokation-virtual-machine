[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **convert_dice**

# givm::convert_dice

定义于头文件 `<givm/definition.hpp>`

将玩家骰池中指定的元素骰转换为等量的目标元素骰，保持骰池总数不变。转换不会触发 [`dice_added`](../events/dice_added.md) 或 [`dice_removed`](../events/dice_removed.md)。

```cpp
struct convert_dice
{
    using error_type = convert_dice_error;
    using input_type = convert_dice_input;

    relative_player player = static_cast<relative_player>(-1);
    dice_counts dice{};
    elemental_dice target = elemental_dice::omni;
};
```

指定 [`player`](relative_player.md) 为 `self` 或 `opponent` 时，使用固定参数。默认构造的 `convert_dice{}` 从 [`convert_dice_input`](../command_inputs/convert_dice_input.md) 读取玩家 ID、各类骰子数量和目标类型。

[`dice`](../../enums/dice_counts.md) 指定要转换的各类骰子数量，[`target`](../../enums/elemental_dice.md) 默认为万能元素骰。定义自行决定选择哪些骰子。未选中的骰子保留原类型，选中目标类型的骰子也保持原样。选择零枚骰子时没有效果。

执行时每类骰子都必须足够，转换后目标类型的骰子数量不能超过 255。若要把本方所有骰子转换成万能元素骰，可直接提交当前骰池。

```cpp
const auto player = context.entity().player().id();
return context.invoke(effect, givm::convert_dice_input{ player, context.table()[player].state().dice });
```

## 编译检查

`convert_dice_error::cause` 指明原因，`value` 记录无效的枚举值或超限的骰子总数。

| 原因 | 条件 |
| --- | --- |
| `dynamic_input_in_root` | 在初始化或回合根流程中使用动态输入 |
| `invalid_player` | 固定模式下的 `player` 超出 `self`、`opponent` 的范围 |
| `invalid_target` | 固定模式下的 `target` 超出 `elemental_dice` 的范围 |
| `too_many_dice` | 固定模式下所选骰子总数超过 255 |
