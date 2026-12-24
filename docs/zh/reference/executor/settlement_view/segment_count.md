[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_view](../settlement_view.md) / **segment_count**

# givm::settlement_view::segment_count

取得本次输入中有原始记录的段数。连续的空段不占用编号。若只有入手记录且全部在段末被标记为不保留，这些记录仍在输入中，该段仍计入。用 [`settlement_record::segment()`](../settlement_record/segment.md) 读取某条记录所属的段。

```cpp
std::size_t segment_count() const noexcept;
```
