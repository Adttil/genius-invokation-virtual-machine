[givm](../../../reference.md) / [definition_library](../definition_library.md) / **used_skill_flags**

# givm::definition_library::used_skill_flags

```cpp
givm::skill_flags used_skill_flags(skill_view skill) const noexcept;
```

在 [`skill_used`](../../definition/events/skill_used.md) 响应中调用 `context.library().used_skill_flags(context.table()[event.skill])`，按此刻的牌桌判断技能性质。

与 [`using_skill_flags`](using_skill_flags.md) 相比，切入带来的下落攻击仅在 `plunging_status::consumed` 时成立。强制标签和 `normal_as_plunging` 附属仍按当前状态读取。若较早的响应移除该附属，后续响应会看到变化。
