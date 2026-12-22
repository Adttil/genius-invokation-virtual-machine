[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **modify_card_status_state**

# givm::modify_card_status_state

定义于头文件 `<givm/definition.hpp>`

按增量修改卡牌附属状态的层数。

```cpp
struct modify_card_status_state
{
    using error_type = modify_card_status_state_error;
    using input_type = modify_card_status_state_input;
};
```

本命令仅使用[动态输入 `modify_card_status_state_input`](../command_inputs/modify_card_status_state_input.md)。

按增量调整层数后重算整张牌的属性。层数限制在 `0` 到 `UINT32_MAX` 之间。若清零后还需移除，可使用 [`remove_card_status`](remove_card_status.md)。

## 编译检查

动态输入不能用于根流程，错误为 `dynamic_input_in_root`。
