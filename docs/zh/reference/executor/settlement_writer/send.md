[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_writer](../settlement_writer.md) / **send**

# givm::settlement_writer::send

安排一次普通事件的单播。`id` 对应的实体类别须能[订阅](../../definition/subscribed_events.md)该事件。只有指定实体收到通知，不更新历史摘要。例如 `output.send(id, round_ended{})` 可以只触发某个召唤物的结束阶段，不附加真正结束回合时的收尾。

```cpp
template<class TId, class TEvent>
    requires std::same_as<TId, entity_id<TId::category>> /* 限该类别可订阅的普通事件 */
void send(TId id, const TEvent& event, response_filter filter = response_filter::active);
```

传入 `player_id` 和 [`this_routine_call`](../../definition/events/this_routine_call.md) 可指定一方调用例程。单播 [`after_damage`](../../definition/events/after_damage.md) 时使用本次整理中生成的事件。

[`filter`](../response_filter.md) 决定这次单播的响应条件。默认跳过已失效实体和已被击倒角色的技能、附属。若要让支援响应自身的离场通知，可以传入 `response_filter::unconditional`，见 [`dispatch`](dispatch.md#先通知离场的支援)。
