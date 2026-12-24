[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_writer](../settlement_writer.md) / **dispatch**

# givm::settlement_writer::dispatch

在选定一次广播的响应者后，先处理其他工作，再让原先选中的实体响应。例如，击倒后清理附属可能引发换人。用 `dispatch` 可以保持换人前的响应顺序，同时让响应者读取换人后的牌桌。

```cpp
template<class TEvent, class Between>
    requires std::invocable<Between, pending_broadcast<TEvent>&> /* TEvent 须为可广播的普通事件 */
void dispatch(const TEvent& event, Between&& between,
              std::type_identity_t<collect_fn<TEvent>> collect = nullptr);
```

`event` 和可选的 [`collect`](../collect_fn.md) 与 [`broadcast`](broadcast.md) 相同。`between` 必填，在整理期间由 `dispatch` 立即调用一次，用来安排中间工作。此时尚未收集候选者。整理函数返回后，轮到这次广播时才按以下顺序执行。

1. 按 `collect` 选定响应者、定义及先后顺序。未提供时使用[全场广播](../../definition/events.md#全场广播)顺序。
2. 依次完成 `between` 安排的工作。若其中还有 `dispatch`，内层广播先完整结束，再继续外层。即使外层没有候选者，也执行这些工作。
3. 按原顺序通知仍有效的候选者。中间新增的实体不会加入本次名单。

`dispatch` 不自动更新历史。在 `between` 中调用 [`pending.record_history()`](../pending_broadcast/record_history.md) 可指定本次广播的历史更新时间。若只需正常更新历史并通知，直接使用 `broadcast`。

## 击倒时的顺序

对已确认击倒的 [`after_damage`](../../definition/events/after_damage.md)，下面的写法先选定响应者，再清理被击倒角色的附属、更新历史，最后通知。是否需要[检查出战](check_active_characters.md)单独安排。

```cpp
output.dispatch(event, [&](auto& pending) {
    output.clear_defeated_attachments(event);
    pending.record_history();
});
```

如果希望附属清理期间新增的实体也有机会响应，可在调用 `output.broadcast(event)` 之前单独安排 `output.clear_defeated_attachments(event)`。
