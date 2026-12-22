[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **transfer_support_input**

# givm::transfer_support_input

定义于头文件 `<givm/definition.hpp>`

[`transfer_support`](../commands/transfer_support.md) 的动态输入，指定要移交给另一方的支援。

```cpp
struct transfer_support_input
{
    support_id support;
};
```

`support` 必须指向有效支援。同一方有多个同名支援时，可通过该 ID 精确指定其中一个。
