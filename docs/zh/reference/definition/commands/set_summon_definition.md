[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **set_summon_definition**

# givm::set_summon_definition

定义于头文件 `<givm/definition.hpp>`

原位更换召唤物的定义。

```cpp
struct set_summon_definition
{
    using error_type = set_summon_definition_error;
    using input_type = set_summon_definition_input;
};
```

本命令仅使用[动态输入 `set_summon_definition_input`](../command_inputs/set_summon_definition_input.md)。

保留召唤物的实体 ID、位置以及 [`summon_state`](../../table/summon_state.md) 中的效果量和剩余次数。更换时不按新定义的上限裁剪状态，不触发离场或召唤效果。

## 编译检查

动态输入不能用于根流程，错误为 `dynamic_input_in_root`。
