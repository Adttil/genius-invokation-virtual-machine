[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **convert_dice_input**

# givm::convert_dice_input

定义于头文件 `<givm/definition.hpp>`

[`convert_dice`](../commands/convert_dice.md) 的动态输入。

```cpp
struct convert_dice_input
{
    player_id player;
    dice_counts dice;
    elemental_dice target = elemental_dice::omni;
};
```

`player` 指定玩家，[`dice`](../../enums/dice_counts.md) 指定每种元素骰的转换数量，[`target`](../../enums/elemental_dice.md) 指定目标类型，默认为万能元素骰。

执行时玩家的骰池必须包含所选的全部骰子。转换后目标类型的骰子数量为 `原有数量 - dice[target] + dice.total()`，最多为 255。
