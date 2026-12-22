[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **remove_card_status**

# givm::remove_card_status

定义于头文件 `<givm/definition.hpp>`

移除指定的卡牌附属状态。

```cpp
struct remove_card_status
{
    using error_type = remove_card_status_error;
    using input_type = remove_card_status_input;
};
```

本命令仅使用[动态输入 `remove_card_status_input`](../command_inputs/remove_card_status_input.md)。

移除后按原顺序应用剩余有效状态，重算整张牌的属性。以后再添加同一定义时会将它放到末尾。

## 编译检查

动态输入不能用于根流程，错误为 `dynamic_input_in_root`。
