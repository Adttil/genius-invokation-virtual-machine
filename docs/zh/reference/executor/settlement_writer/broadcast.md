[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_writer](../settlement_writer.md) / **broadcast**

# givm::settlement_writer::broadcast

安排一次普通事件的广播。执行到这里时，先选定响应者，再为本次事件更新[历史摘要](../../definition/history_summary.md)，最后依次通知仍有效的响应者。即使没有实体响应，也会更新订阅了该事件的摘要。

```cpp
template<class TEvent> // 可广播的普通事件
void broadcast(const TEvent& event, std::type_identity_t<collect_fn<TEvent>> collect = nullptr);
```

省略 `collect` 时采用[全场广播](../../definition/events.md#全场广播)顺序。传入[收集函数](../collect_fn.md)可以改变通知范围或次序。

至少一种实体类别须能[订阅](../../definition/subscribed_events.md)该普通事件。[例程调用](../../definition/events/this_routine_call.md)只能[单播](send.md)。[`this_character_defeated`](../../definition/events/this_character_defeated.md) 由[清理附属](clear_defeated_attachments.md)产生。伤害广播可直接使用本次整理中 [`make_after_damage`](make_after_damage.md) 生成的事件。

广播本身不安排附属清理、技能收尾、回合收尾或选出战检查。若要在选定响应者后、收到通知前插入工作，请使用 [`dispatch`](dispatch.md)。
