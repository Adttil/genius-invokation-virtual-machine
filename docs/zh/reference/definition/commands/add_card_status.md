[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **add_card_status**

# givm::add_card_status

定义于头文件 `<givm/definition.hpp>`

给手牌或牌堆中的牌附加状态。

```cpp
struct add_card_status
{
    using error_type = add_card_status_error;
    using input_type = add_card_status_input;
};
```

本命令仅使用[动态输入 `add_card_status_input`](../command_inputs/add_card_status_input.md)。

首次附加时放在现有状态末尾，立即应用一次 [`card_state_modification`](../queries/card_state_modification.md)。重复附加相同定义时，原地累加层数，保留顺序并重算属性。两种情况都会登记一次 [`card_status_added`](../events/card_status_added.md)。

## 编译检查

动态输入不能用于根流程，错误为 `dynamic_input_in_root`。
