[givm](../../../reference.md) / [definition_library](../definition_library.md) / **skill_flags**

# givm::definition_library::skill_flags

```cpp
template<definition_category Category>
requires (Category == definition_category::skill || Category == definition_category::attachment)
givm::skill_flags skill_flags(definition_id<Category> id) const noexcept;
```

按定义标签查询技能固有性质。技能和替代行动附属都可使用这些标签。

| 标签 | [`skill_flag_bits`](../../enums/skill_flag_bits.md) |
| --- | --- |
| `normal_attack` | `normal_attack` |
| `elemental_skill` | `elemental_skill` |
| `elemental_burst` | `elemental_burst` |
| `always_charged` | `charged_attack` |
| `always_plunging` | `plunging_attack` |

强制性质对非普通攻击也生效。需要计入骰子、切换和附属效果时，使用 [`using_skill_flags`](using_skill_flags.md) 或 [`used_skill_flags`](used_skill_flags.md)。
