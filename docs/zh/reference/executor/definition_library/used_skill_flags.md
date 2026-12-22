[givm](../../../reference.md) / [definition_library](../definition_library.md) / **used_skill_flags**

# givm::definition_library::used_skill_flags

```cpp
givm::skill_flags used_skill_flags(const skill_used& event, const table& table) const noexcept;
```

在 [`skill_used`](../../definition/events/skill_used.md) 响应中调用 `context.library().used_skill_flags(event, context.table())`。通过 `event.definition_id` 取得本次使用的技能固有性质，包括定义标签强制赋予的性质。即使技能已[更换定义](../../definition/commands/set_skill_definition.md)，此处仍使用原定义。

与 [`using_skill_flags`](using_skill_flags.md) 相比，切入带来的下落攻击仅在 `plunging_status::consumed` 时成立。重击资格和 `normal_as_plunging` 附属按当前牌桌读取。若较早的响应移除该附属，后续响应会看到变化。
