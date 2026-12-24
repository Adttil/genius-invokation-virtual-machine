[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_view](../settlement_view.md) / **table**

# givm::settlement_view::table

读取最后一段收尾后的 [`table`](../../table/table.md)。例如，可查看哪些角色已经确认击倒。先前段中的入手记录是否保留应读取 [`settlement_record::retained()`](../settlement_record/retained.md)，后续段可能已转移该牌。

```cpp
const givm::table& table() const noexcept;
```
