[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **set_card_status_state**

# givm::set_card_status_state

定义于头文件 `<givm/definition.hpp>`

覆盖卡牌附属状态的数据。

```cpp
struct set_card_status_state
{
    using error_type = set_card_status_state_error;
    using input_type = set_card_status_state_input;
};
```

本命令仅使用[动态输入 `set_card_status_state_input`](../command_inputs/set_card_status_state_input.md)。

替换指定状态的数据后重算整张牌的属性。状态顺序保持不变，层数为零也不会移除状态。

## 编译检查

动态输入不能用于根流程，错误为 `dynamic_input_in_root`。
