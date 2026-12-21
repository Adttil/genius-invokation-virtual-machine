[givm](../../../reference.md) / [definition_library](../definition_library.md) / **is_preparing_skill**

# givm::definition_library::is_preparing_skill

```cpp
bool is_preparing_skill(attachment_definition_id id) const noexcept;
```

查询附属定义是否带 `preparing_skill` 标签。准备与否可用于处理附属加入等效果。能否代替玩家行动取决于是否响应 [`this_action_replacement`](../../definition/events/this_action_replacement.md)。
