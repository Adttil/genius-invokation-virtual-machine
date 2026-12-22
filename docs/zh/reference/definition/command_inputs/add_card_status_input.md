[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **add_card_status_input**

# givm::add_card_status_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct add_card_status_input
{
    card_id card;
    card_status_definition_id definition;
    status_state state{ 1 };
};
```

[`add_card_status`](../commands/add_card_status.md) 的动态输入。用 [`card_id`](../../table/card_id.md) 指定牌，用 `definition` 指定状态定义。`state.count` 默认是 1，累加上限为 `UINT32_MAX`。
