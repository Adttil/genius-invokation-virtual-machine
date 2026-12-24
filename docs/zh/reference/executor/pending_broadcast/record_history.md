[givm](../../../reference.md) / [执行](../../executor.md) / [pending_broadcast](../pending_broadcast.md) / **record_history**

# givm::pending_broadcast::record_history

在当前安排位置为本次广播登记一次[历史摘要](../../definition/history_summary.md)更新。更新时使用 [`dispatch`](../settlement_writer/dispatch.md) 传入的事件，无须再次提供事件对象。

```cpp
void record_history() const;
```

例如，先安排清理被击倒角色的附属，再调用 `pending.record_history()`。清理期间的响应看不到本次伤害的历史更新，之后的伤害响应可以看到。省略调用时 `dispatch` 不自动更新历史。
