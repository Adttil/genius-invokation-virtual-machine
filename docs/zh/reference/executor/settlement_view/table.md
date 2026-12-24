[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_view](../settlement_view.md) / **table**

# givm::settlement_view::table

读取最后一段收尾后的 [`table`](../../table/table.md)。例如，可查看哪些角色已经确认击倒。若要知道一张牌在某个较早的段结束时是否还在手中，请读取 [`settlement_record::in_hand_at_segment_end()`](../settlement_record/in_hand_at_segment_end.md)，后续段可能已转移该牌。

```cpp
const givm::table& table() const noexcept;
```
