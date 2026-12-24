[givm](../../../reference.md) / [执行](../../executor.md) / [responder_collector](../responder_collector.md) / **table**

# givm::responder_collector::table

取得开始收集本次广播的响应者时的[牌桌](../../table/table.md)。先前的结算工作可能已经改变局面。例如，轮到广播时出战角色可能已经切换。

```cpp
const givm::table& table() const noexcept;
```
