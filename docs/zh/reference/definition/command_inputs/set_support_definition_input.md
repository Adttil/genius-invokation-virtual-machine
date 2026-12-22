[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **set_support_definition_input**

# givm::set_support_definition_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct set_support_definition_input
{
    support_id support;
    support_definition_id definition;
};
```

[`set_support_definition`](../commands/set_support_definition.md) 的动态输入。用 [`support_id`](../../table/support_id.md) 指定支援，用 [`support_definition_id`](../../table/support_definition_id.md) 指定新的定义。
