[givm](../../reference.md) / [执行](../executor.md) / **settlement_record_kind**

# givm::settlement_record_kind

定义于头文件 `<givm/compile.hpp>`

描述[结算记录](settlement_record.md)所代表的工作。通过 [`kind()`](settlement_record/kind.md) 读取。

| 枚举项 | 语义 |
| --- | --- |
| `broadcast` | 普通全场广播 |
| `single` | 指定实体的单播，包括通过 [`defer_routine`](../definition/commands/defer_routine.md) 登记的例程调用 |
| `removal` | [原样转发](settlement_writer/forward.md)时先选定广播响应者，再执行自身离场或舍弃效果，最后更新历史并发送广播 |
| `deferred_effect` | 已准备入口及输入的[延迟效果](../definition/commands/defer_effect.md) |
| `selection` | 请求玩家[挑选](../definition/commands/select.md)，随后执行所选例程 |
| `hand_entry` | [`hand_card_added`](../definition/events/hand_card_added.md) 或 [`card_drawn`](../definition/events/card_drawn.md) |
| `damage` | 一次 [`damage_hit`](../definition/events/damage_hit.md)，可用于构造 [`after_damage`](settlement_writer/make_after_damage.md) 通知 |
| `finish_skill` | 清除使用技能的一方仍为 `consumed` 的下落攻击状态 |
| `finish_round` | 将双方的下落攻击状态清为 `none` |

最后两项是独立的收尾工作。两者分别沿用 `skill_used` 与 `round_ended` 的数据，可用 [`get<T>()`](settlement_record/get.md) 取得。即使没有响应者，内置规则仍执行收尾。只向召唤物单播 `round_ended` 不会附带 `finish_round`。
