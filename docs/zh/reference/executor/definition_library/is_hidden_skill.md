[givm](../../../reference.md) / [definition_library](../definition_library.md) / **is_hidden_skill**

# givm::definition_library::is_hidden_skill

```cpp
bool is_hidden_skill(skill_definition_id id) const noexcept;
```

查询技能定义是否带 `hidden_skill` 标签。带此标签的技能不进入玩家的主动使用候选。定义仍可通过 [`use_skill`](../../definition/commands/use_skill.md) 调用。
