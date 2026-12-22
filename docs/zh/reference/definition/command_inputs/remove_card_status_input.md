[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **remove_card_status_input**

# givm::remove_card_status_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct remove_card_status_input
{
    card_status_id status;
};
```

[`remove_card_status`](../commands/remove_card_status.md) 的动态输入。用 [`card_status_id`](../../table/card_status_id.md) 指定要移除的状态。
