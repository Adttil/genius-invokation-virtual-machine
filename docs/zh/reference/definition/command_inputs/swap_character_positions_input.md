[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **swap_character_positions_input**

# givm::swap_character_positions_input

定义于头文件 `<givm/definition.hpp>`

用两个角色 ID 指定 [`swap_character_positions`](../commands/swap_character_positions.md) 要交换位置的角色。即使提交输入后队伍顺序发生变化，命令仍会交换这两个角色执行时所在的位置。

```cpp
struct swap_character_positions_input
{
    character_id first;
    character_id second;
};
```

`first` 和 `second` 必须指向同一方的有效角色，允许指向同一角色。角色已经阵亡但仍在场时也可指定。
