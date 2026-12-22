[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **set_card_status_state_input**

# givm::set_card_status_state_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct set_card_status_state_input
{
    card_status_id status;
    status_state state;
};
```

[`set_card_status_state`](../commands/set_card_status_state.md) 的动态输入。用 [`card_status_id`](../../table/card_status_id.md) 指定已有状态。`state` 是替换后的完整数据。
