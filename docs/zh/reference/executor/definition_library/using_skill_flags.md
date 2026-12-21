[givm](../../../reference.md) / [definition_library](../definition_library.md) / **using_skill_flags**

# givm::definition_library::using_skill_flags

```cpp
template<class T>
requires (std::same_as<T, skill_view> || std::same_as<T, attachment_view>)
givm::skill_flags using_skill_flags(T source) const noexcept;
```

按当前牌桌判断使用技能时的性质。先取得 [`skill_flags`](skill_flags.md) 返回的固有性质。若为普通攻击，所属玩家的 `can_charge` 为真时追加重击，[`plunging`](../../enums/plunging_status.md) 为 `eligible` 或 `consuming` 时追加下落攻击。该玩家当前出战角色具有带 `normal_as_plunging` 标签的附属时，普通攻击也视为下落攻击。

技能报价、生效前通知、自身效果和替代行动分别在各自开始时取得性质。使用后响应请调用 [`used_skill_flags`](used_skill_flags.md)。
