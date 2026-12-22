[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **set_health**

# givm::set_health

定义于头文件 `<givm/definition.hpp>`

直接设定一名角色的生命值。该操作不会触发伤害、治疗或复苏相关事件。

```cpp
struct set_health
{
    using error_type = set_health_error;
    using input_type = set_health_input;

    relative_character_target target{ {}, std::numeric_limits<std::int32_t>::max() };
    std::uint32_t value{};
};
```

显式指定 [`target`](../events/relative_character_target.md) 时，命令在执行时按相对位置寻找单个角色。找不到目标时跳过。默认构造的 `set_health{}` 从 [`set_health_input`](../command_inputs/set_health_input.md) 读取角色 ID 和生命值。

角色必须尚未阵亡且当前生命值大于零。对濒死或已阵亡的角色执行此命令没有效果。新生命值为 `min(value, max_health)`，其中 `value` 必须大于零，上限取自执行时的角色状态。

例如，同一效果可以依次将双方出战角色的生命值设为 5。

```cpp
context.add_normal_effect(
    givm::set_health{ .target = { givm::relative_player::self }, .value = 5 },
    givm::set_health{ .target = { givm::relative_player::opponent }, .value = 5 });
```

## 编译检查

`set_health_error::cause` 指明原因，枚举参数无效时 `value` 记录其底层数值。

| 原因 | 条件 |
| --- | --- |
| `dynamic_input_in_root` | 在初始化或回合根流程中使用动态输入 |
| `invalid_target_player` | 固定模式下的 `target.player` 超出 `self`、`opponent` 的范围 |
| `invalid_target_selection` | 固定模式下的 `target.selection` 不是 `character_selection::character` |
| `zero_value` | 固定模式下的 `value` 为零 |
