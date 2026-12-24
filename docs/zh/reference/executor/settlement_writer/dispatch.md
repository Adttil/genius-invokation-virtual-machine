[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_writer](../settlement_writer.md) / **dispatch**

# givm::settlement_writer::dispatch

在选定一次广播的响应者后，先处理其他工作，再让原先选中的实体响应。中间发生的换人或实体入场会改变后续响应者读到的牌桌，但不会改变本次广播的名单和顺序。

```cpp
template<class TEvent, class Between>
    requires std::invocable<Between, pending_broadcast<TEvent>&> /* TEvent 须为可广播的普通事件 */
void dispatch(const TEvent& event, Between&& between,
              std::type_identity_t<collect_fn<TEvent>> collect = nullptr);
```

`event` 和可选的 [`collect`](../collect_fn.md) 与 [`broadcast`](broadcast.md) 相同。`between` 必填，在整理期间由 `dispatch` 立即调用一次，用来安排中间工作。此时尚未收集候选者。整理函数返回后，轮到这次广播时才按以下顺序执行。

1. 按 `collect` 选定响应者、定义及先后顺序。未提供时使用[全场广播](../../definition/events.md#全场广播)顺序。
2. 依次完成 `between` 安排的工作。若其中还有 `dispatch`，内层广播先完整结束，再继续外层。即使外层没有候选者，也执行这些工作。
3. 按原顺序通知符合[响应条件](../response_filter.md)的候选者。中间新增的实体不会加入本次名单。

`dispatch` 不自动更新历史。在 `between` 中调用 [`pending.record_history()`](../pending_broadcast/record_history.md) 可指定本次广播的历史更新时间。若只需正常更新历史并通知，直接使用 `broadcast`。

## 先通知离场的支援

下例先按默认顺序选定场上的实体，已离场的支援不在其中。随后让该支援单独处理自己的离场事件，再更新历史，最后通知选中的实体。支援自身响应时尚未计入本次离场。

```cpp
if (record.holds<givm::support_removed>())
{
    const auto& event = record.get<givm::support_removed>();
    output.dispatch(event, [&](auto& pending) {
        output.send(event.support, event, givm::response_filter::unconditional);
        pending.record_history();
    });
}
```
