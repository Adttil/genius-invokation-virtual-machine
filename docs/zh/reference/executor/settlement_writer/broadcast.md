[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_writer](../settlement_writer.md) / **broadcast**

# givm::settlement_writer::broadcast

安排一次普通事件的广播。执行到这里时，先选定响应者，再为本次事件更新[历史摘要](../../definition/history_summary.md)，最后依次通知符合[响应条件](../response_filter.md)的实体。即使没有实体响应，也会更新订阅了该事件的摘要。

```cpp
template<class TEvent> // 可广播的普通事件
void broadcast(const TEvent& event, std::type_identity_t<collect_fn<TEvent>> collect = nullptr);
```

省略 `collect` 时采用[全场广播](../../definition/events.md#全场广播)顺序。传入[收集函数](../collect_fn.md)可以改变通知范围或次序。例如，要让[离场实体自身](forward.md)或[被击倒角色的技能和附属](../settlement_fn.md#示例)优先响应，需在收集函数中显式加入它们。

至少一种实体类别须能[订阅](../../definition/subscribed_events.md)该普通事件。[例程调用](../../definition/events/this_routine_call.md)只能[单播](send.md)。伤害广播可直接使用本次整理中 [`make_after_damage`](make_after_damage.md) 生成的事件。

广播本身不安排技能收尾、回合收尾或[重新选择出战](ensure_active_characters_alive.md)。若要在选定响应者后、收到通知前插入工作，请使用 [`dispatch`](dispatch.md)。
