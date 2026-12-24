[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_writer](../settlement_writer.md) / **send**

# givm::settlement_writer::send

安排一次普通事件的单播。`id` 对应的实体类别须能[订阅](../../definition/subscribed_events.md)该事件。只有指定实体收到通知，不更新其他实体或历史摘要。例如 `output.send(id, round_ended{})` 可以只触发某个召唤物的结束阶段，不附加真正结束回合时的收尾。

传入 `player_id` 和 [`this_routine_call`](../../definition/events/this_routine_call.md) 可指定一方调用例程。伤害通知和击倒清理分别使用 [`broadcast`](broadcast.md) 的汇总重载和 [`clear_defeated_attachments`](clear_defeated_attachments.md)，不能直接单播 `after_damage` 或 `this_character_defeated`。

```cpp
template<class TId, class TEvent>
    requires std::same_as<TId, entity_id<TId::category>> && /* 该类别可订阅的普通事件，排除两种伤害通知 */
void send(TId id, const TEvent& event);
```
