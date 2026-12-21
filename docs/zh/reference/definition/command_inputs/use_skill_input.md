[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **use_skill_input**

# givm::use_skill_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct use_skill_input
{
    variant_entity_id<entity_category::skill, entity_category::player> source;
    optional_skill_definition_id definition{};
    action_targets targets{};
};
```

[`use_skill`](../commands/use_skill.md) 的动态输入。`source` 为 `skill_id` 时直接选择这个技能实体，忽略 `definition`。`source` 为 `player_id` 时，按命令执行时该方的出战角色选技。给出 `definition` 时选首个匹配定义的技能，省略时选首个普通攻击。`targets` 的空槽表示未选目标。

例如，已知技能实体 `skill`、玩家 `player` 及技能定义 `definition` 时，可以分别构造以下输入。

```cpp
givm::use_skill_input direct{ .source = skill };
givm::use_skill_input by_definition{ .source = player, .definition = definition };
givm::use_skill_input normal{ .source = player };
```
