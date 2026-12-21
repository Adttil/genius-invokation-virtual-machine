[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **generate_combat_status_input**

# givm::generate_combat_status_input

定义于头文件 `<givm/definition.hpp>`

[generate_combat_status](../commands/generate_combat_status.md) 的动态输入，指定本次出战状态的目标、定义和状态。

```cpp
struct generate_combat_status_input
{
    player_id player;
    definition_id<givm::definition_category::combat_status> definition;
    combat_status_state state{
        std::numeric_limits<std::uint32_t>::max(),
        std::numeric_limits<std::uint32_t>::max()
    };
};
```

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `player` | `player_id` | 目标玩家 |
| `definition` | `definition_id<givm::definition_category::combat_status>` | 本次使用的定义 |
| `state` | `combat_status_state` | 本次请求的状态。省略整个成员时两个字段均为 `UINT32_MAX`。仅在命令的 `ignore_limit` 为 `false` 时按定义上限裁剪 |

显式指定 `.state = {}` 时，两个字段均为零；部分初始化 `state` 时，省略的字段也会初始化为零。
