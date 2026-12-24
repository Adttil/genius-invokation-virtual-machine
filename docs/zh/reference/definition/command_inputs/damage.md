[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **damage**

# givm::damage

定义于头文件 `<givm/definition.hpp>`。

一次伤害的来源、目标和数值，用作 [`deal_damage_input`](deal_damage_input.md) 数组的元素。单个元素可以选择一个角色或一个角色范围。

```cpp
struct damage
{
    damage_source_id source;
    character_target target;
    std::uint32_t value;
    std::uint16_t multiplier_numerator = 1;
    std::uint16_t multiplier_denominator = 1;
    damage_type type;
    damage_flags flags;
};
```

来源可以是牌、角色、技能、召唤物等实体 ID。[`character_target`](../events/character_target.md) 同时指定定位方式和选择范围。`.target = id` 只命中该角色，`.target = { id, character_selection::others }` 选择同队其他角色。相对位置在命令执行时确定。

普通目标不会自动转移到其他存活角色。同段零生命但仍 `alive` 的角色继续参与伤害计算和反应；确认击倒后跳过。明确使用 `prioritized` 才会从锚点开始按循环顺序寻找第一名 `alive && health > 0` 的角色，此选择不改变出战位置。

`value` 是基础伤害，倍率默认 1，分母不能为零。每个命中分别参与伤害修饰及反应。默认按目标汇总，逐段通知，也可以选择逐击通知。具体计算规则见 [`deal_damage`](../commands/deal_damage.md)。
