[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **character_target**

# givm::character_target

定义于头文件 `<givm/definition.hpp>`

[`damage`](../command_inputs/damage.md) 和 [`heal_input::item`](../command_inputs/heal_input/item.md) 共用的角色目标。它把角色位置和选择范围放在一起，支持提前指定角色，也可以在命令执行时按当时的出战位置定位。

```cpp
class character_target
{
public:
    constexpr character_target() noexcept = default;
    constexpr character_target(character_id id, character_selection selection = character_selection::character) noexcept;
    constexpr character_target(relative_character_target target) noexcept;
    constexpr const character_id* absolute() const noexcept;
    constexpr const relative_character_target* relative() const noexcept;
    constexpr character_selection selection() const noexcept;
    constexpr optional_character_id resolve(const table& table, player_id self) const;
    constexpr optional_character_id resolve(const auto& context) const;
};
```

`absolute()` 和 `relative()` 分别返回具体 ID 或[相对位置](relative_character_target.md)的指针，未采用的那一种返回空指针。`selection()` 返回[选择范围](../commands/character_selection.md)。

`resolve` 返回作为范围起点的角色 ID。具体 ID 直接定位，相对位置依据 `self`、当时的出战角色和偏移量定位。传入响应上下文时以响应实体的所属玩家为本方。没有可定位的位置时返回空 ID。

`others` 和 `all` 从该起点展开。伤害专用的 `prioritized` 从起点循环寻找仍存活且生命值大于零的首个角色，没有合格角色时返回空 ID。普通单体目标不会自动转移。
