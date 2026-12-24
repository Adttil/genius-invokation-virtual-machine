[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_writer](../settlement_writer.md) / **send**

# givm::settlement_writer::send

安排一次普通事件的单播。`id` 对应的实体类别须能[订阅](../../definition/subscribed_events.md)该事件。只有指定实体收到通知，不更新历史摘要。例如 `output.send(id, round_ended{})` 可以只触发某个召唤物的结束阶段，不附加真正结束回合时的收尾。

```cpp
template<class TId, class TEvent>
    requires std::same_as<TId, entity_id<TId::category>> /* 限该类别可订阅的普通事件，排除 this_character_defeated */
void send(TId id, const TEvent& event);
```

传入 `player_id` 和 [`this_routine_call`](../../definition/events/this_routine_call.md) 可指定一方调用例程。单播 [`after_damage`](../../definition/events/after_damage.md) 时使用本次整理中生成的事件。击倒清理由 [`clear_defeated_attachments`](clear_defeated_attachments.md) 另行安排。

已失效的实体不会响应普通单播。若要触发刚离场实体的自身效果，请用 [`send_removed`](send_removed.md)。
