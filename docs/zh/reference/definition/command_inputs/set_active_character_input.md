[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **set_active_character_input**

# givm::set_active_character_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct set_active_character_input
{
    character_id current;
};
```

切换出战角色的动态输入。目标须是有效存活角色；重复选择当前角色无效果。 配合 [`set_active_character`](../commands/set_active_character.md) 和 [`handle_context::invoke`](../../executor/handle_context/invoke.md) 使用。

## 注意

`current` 指定要切入的角色。实际切换时，执行器从牌桌取得原出战角色，连同新出战角色一起写入 [`active_character_changed`](../events/active_character_changed.md)。
