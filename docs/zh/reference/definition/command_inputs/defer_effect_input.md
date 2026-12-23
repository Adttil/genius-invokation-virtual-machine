[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **defer_effect_input**

# givm::defer_effect_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct defer_effect_input
{
    normal_effect entry;
    effect_inputs inputs;
};
```

保存动态 [`defer_effect`](../commands/defer_effect.md) 的目标入口及全部参数。使用 [`defer_invoke`](../defer_invoke.md) 准备此输入。固定形式另用 [`fixed_defer_invoke`](../fixed_defer_invoke.md) 准备编译检查所需的数据。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `entry` | [`normal_effect`](../effect.md) | 目标效果入口 |
| `inputs` | [`effect_inputs`](../effect_inputs.md) | 目标效果的完整参数；默认构造表示无参数 |

## 注意

参数按目标效果的命令顺序提供；仅动态命令占输入位置。可以嵌套使用 `defer_invoke`，为目标效果中的其他延迟命令继续准备参数。

本对象拥有已准备的参数和数组内容。原数组在 `defer_invoke` 完成后即可销毁。本对象在 [`invoke`](../../executor/handle_context/invoke.md) 完成复制后也可销毁。

目标入口须来自配套定义库，参数须符合其协议。动态调用只在 Debug 构建中检查。固定形式在 Debug 和 Release 构建中都会进行编译检查，包括嵌套参数。
