[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **set_skill_definition_input**

# givm::set_skill_definition_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct set_skill_definition_input
{
    skill_id skill;
    skill_definition_id definition;
};
```

[`set_skill_definition`](../commands/set_skill_definition.md) 的动态输入。用 [`skill_id`](../../table/skill_id.md) 指定技能，用 [`skill_definition_id`](../../table/skill_definition_id.md) 指定新的定义。
