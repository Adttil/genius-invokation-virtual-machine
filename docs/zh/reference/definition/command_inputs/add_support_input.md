[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **add_support_input**

# givm::add_support_input

定义于头文件 `<givm/definition.hpp>`

[add_support](../commands/add_support.md) 的动态输入，指定本次支援的目标、定义和状态。

```cpp
struct add_support_input
{
    player_id player;
    definition_id<givm::definition_category::support> definition;
    support_state state{
        std::numeric_limits<std::uint32_t>::max(),
        std::numeric_limits<std::uint32_t>::max()
    };
};
```

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `player` | `player_id` | 目标玩家 |
| `definition` | `definition_id<givm::definition_category::support>` | 本次使用的定义 |
| `state` | `support_state` | 本次请求的状态。省略整个成员时两个字段均为 `UINT32_MAX`。仅在命令的 `ignore_limit` 为 `false` 时按定义上限裁剪 |

显式指定 `.state = {}` 时，两个字段均为零；部分初始化 `state` 时，省略的字段也会初始化为零。
