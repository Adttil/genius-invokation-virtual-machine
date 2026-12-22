[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **modify_card_status_state_input**

# givm::modify_card_status_state_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct modify_card_status_state_input
{
    card_status_id status;
    std::int64_t count;
};
```

[`modify_card_status_state`](../commands/modify_card_status_state.md) 的动态输入。用 [`card_status_id`](../../table/card_status_id.md) 指定已有状态。`count` 为有符号增量，负数表示扣减。
