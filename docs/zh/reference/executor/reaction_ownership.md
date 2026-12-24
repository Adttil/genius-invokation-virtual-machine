[givm](../../reference.md) / [执行](../executor.md) / **reaction_ownership**

# givm::reaction_ownership

定义于头文件 `<givm/compile.hpp>`

当元素组合产生反应时，决定查询哪一方的反应表。双方通过牌组替换的反应定义可以不同。伤害和直接附着共用 [`compile_options::reaction_owner`](compile_options.md) 的设置。

```cpp
enum class reaction_ownership : std::uint8_t { opponent_of_target, source };
```

| 值 | 选择的反应表 |
| --- | --- |
| `opponent_of_target` | 发生反应的角色所属玩家的对手，默认规则 |
| `source` | 引发反应的实体所属玩家，即事件的 `source_player()` |

例如，己方技能为己方附着元素并引发结晶时，默认规则使用对方的结晶定义，选择 `source` 时使用己方的结晶定义。随库提供的结晶效果为所选一方生成护盾。两种规则下 [`after_elemental_reaction`](../definition/events/after_elemental_reaction.md) 中记录的引发者都保持为原来的技能，`reaction.player_id()` 则反映选中的一方。
