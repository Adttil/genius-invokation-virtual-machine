[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **damage_target**

# givm::damage_target

定义于头文件 `<givm/definition.hpp>`

[`damage`](../command_inputs/deal_damage_input.md) 用于定位角色的描述。既可以绑定具体角色，也可以在执行时相对出战位置定位一个角色。精确角色分支由 `damage::selection` 决定作用范围；相对目标分支由 `relative_character_target::selection` 决定作用范围，并忽略 `damage::selection`。

```cpp
using damage_target = std::variant<character_id, relative_character_target>;
```

| 分支 | 说明 |
| --- | --- |
| [`character_id`](../../table/character_id.md) | 一个具体角色 |
| [`relative_character_target`](relative_character_target.md) | 先按当前效果的本方或对方确定玩家，再按其当前出战位置循环偏移并寻找存活角色 |

两种分支都能配合 [`character_selection`](../commands/character_selection.md) 选择范围。需要命中多个独立的精确目标时，响应可以通过同一个 [`deal_damage_input`](../command_inputs/deal_damage_input.md) 提交包含多条 `damage` 的数组。

每条伤害描述先确定目标范围，再逐个目标广播 `damage_preparation`，其中的 `target` 为可修改的 `character_id`。后续 `damage_calculation`、`damage_effect` 分别处理每次命中。[`after_damage`](after_damage.md) 每段对每个实际受伤目标通知一次。这三个事件的 `target` 都是只读 `character_id`。
