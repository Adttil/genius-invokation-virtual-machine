[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_writer](../settlement_writer.md) / **record_history**

# givm::settlement_writer::record_history

让订阅了本事件的[历史摘要](../../definition/history_summary.md)在指定位置更新一次，不通知普通实体。例如，只希望记录一次事件并通知某一个实体时，可先安排 `output.record_history(event)` 再安排 [`output.send(id, event)`](send.md)。

```cpp
template<class TEvent> // 可广播的普通事件
void record_history(const TEvent& event);
```

事件要求与 [`broadcast`](broadcast.md) 相同。`broadcast` 已包含一次历史更新。若在 [`dispatch`](dispatch.md) 内为当前广播登记历史，可直接调用 [`pending.record_history()`](../pending_broadcast/record_history.md)。
