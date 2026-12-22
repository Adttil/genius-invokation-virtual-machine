[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **set_support_definition**

# givm::set_support_definition

定义于头文件 `<givm/definition.hpp>`

原位更换支援的定义。

```cpp
struct set_support_definition
{
    using error_type = set_support_definition_error;
    using input_type = set_support_definition_input;
};
```

本命令仅使用[动态输入 `set_support_definition_input`](../command_inputs/set_support_definition_input.md)。

保留支援的实体 ID、位置以及 [`support_state`](../../table/support_state.md) 中的层数和本回合剩余次数。更换时不按新定义的上限裁剪状态，不触发离场或入场效果。

## 编译检查

动态输入不能用于根流程，错误为 `dynamic_input_in_root`。
