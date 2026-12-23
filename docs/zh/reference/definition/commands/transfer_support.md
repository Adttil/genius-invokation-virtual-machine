[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **transfer_support**

# givm::transfer_support

定义于头文件 `<givm/definition.hpp>`

将一张支援移交给另一方。接收方的支援区已满时，支援留在原位。

```cpp
struct transfer_support
{
    using error_type = transfer_support_error;
    using input_type = transfer_support_input;

    relative_player player = relative_player::self;
    optional_support_definition_id definition{};
};
```

指定 `definition` 时，从 [`player`](relative_player.md) 一方的支援区中选择第一个符合该定义的有效支援。该支援必须存在。省略 `definition` 时，通过 [`transfer_support_input`](../command_inputs/transfer_support_input.md) 直接指定要移动的支援。

转移成功时，原 ID 失效，支援在接收方支援区末尾获得新 ID。定义、计数和本回合可用次数原样保留，包括超出定义上限的值。转移后的支援不会再次响应本次广播。

转移不会触发离场事件 [`this_support_remove`](../events/this_support_remove.md)、[`support_removed`](../events/support_removed.md)，也不会触发入场事件 [`this_support_enter`](../events/this_support_enter.md)、[`support_added`](../events/support_added.md)。

## 编译检查

动态输入不能用于根流程，错误为 `dynamic_input_in_root`。固定模式检查玩家取值和定义 ID，错误分别为 `invalid_player`、`invalid_definition`。
