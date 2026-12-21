# givm::skill_flags::is_character_skill

```cpp
[[nodiscard]] constexpr bool is_character_skill() const noexcept;
```

具有 `normal_attack`、`elemental_skill`、`elemental_burst` 中任一分类时返回真。替代行动根据这一结果决定是否按角色技能消耗下落攻击资格。
