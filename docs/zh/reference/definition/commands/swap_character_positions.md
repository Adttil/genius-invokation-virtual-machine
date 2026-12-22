[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **swap_character_positions**

# givm::swap_character_positions

定义于头文件 `<givm/definition.hpp>`

交换同一方两名角色在队伍中的位置。出战角色保持不变，不触发 [`active_character_changed`](../events/active_character_changed.md)。角色及其技能、附属实体的 ID 均保持不变。

```cpp
struct swap_character_positions
{
    using error_type = swap_character_positions_error;
    using input_type = swap_character_positions_input;

    relative_character_target first{};
    relative_character_target second{ {}, std::numeric_limits<std::int32_t>::max() };
};
```

## 输入与效果

固定模式下，命令在交换前按同一套队伍顺序解析 [`first` 和 `second`](../events/relative_character_target.md)。两者必须指定同一方，各自只选一个角色。已阵亡但仍在场的角色也能参与换位。无法定位其中任一角色时跳过本次交换。

默认构造或将 `second.offset` 设为 `std::numeric_limits<std::int32_t>::max()` 时使用动态模式，两个角色都由 [`swap_character_positions_input`](../command_inputs/swap_character_positions_input.md) 指定。

两种模式都允许两次指定同一个角色，此时位置不变。后续命令按新位置解析相对目标。例如，队伍从左到右为甲、乙、丙，甲出战。下面的命令将队伍改为乙、甲、丙，随后把丙的生命值设为 5。

```cpp
context.add_normal_effect(
    givm::swap_character_positions{ .second = { givm::relative_player::self, 1 } },
    givm::set_health{ .target = { givm::relative_player::self, 1 }, .value = 5 });
```

## 编译检查

`swap_character_positions_error::cause` 指明错误原因。枚举参数无效时，`value` 记录其底层数值。

| 原因 | 条件 |
| --- | --- |
| `dynamic_input_in_root` | 初始化或回合根流程使用动态输入 |
| `invalid_first_player`、`invalid_second_player` | 固定模式下相应的 `player` 超出 `self`、`opponent` 的范围 |
| `invalid_first_selection`、`invalid_second_selection` | 固定模式下相应的 `selection` 不等于 `character_selection::character` |
| `different_players` | 固定模式下两个角色分属不同玩家 |
