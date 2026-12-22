[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **set_summon_definition_input**

# givm::set_summon_definition_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct set_summon_definition_input
{
    summon_id summon;
    summon_definition_id definition;
};
```

[`set_summon_definition`](../commands/set_summon_definition.md) 的动态输入。用 [`summon_id`](../../table/summon_id.md) 指定召唤物，用 [`summon_definition_id`](../../table/summon_definition_id.md) 指定新的定义。
