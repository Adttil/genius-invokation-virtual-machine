[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **set_card_count**

# givm::set_card_count

定义于头文件 `<givm/definition.hpp>`

设置一张牌自身的计数。

```cpp
struct set_card_count
{
    using error_type = set_card_count_error;
    using input_type = set_card_count_input;
};
```

本命令仅使用[动态输入 `set_card_count_input`](../command_inputs/set_card_count_input.md)。

直接写入 [`card_state::count`](../../table/card_state.md)。计数随牌转移，重算附属状态时保留。这个计数没有对应的公开附属状态，不触发附加通知。

## 编译检查

动态输入不能用于根流程，错误为 `dynamic_input_in_root`。
