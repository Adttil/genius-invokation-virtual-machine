[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_view](../settlement_view.md) / **segment_count**

# givm::settlement_view::segment_count

取得本次输入中有原始记录的段数。连续的空段不占用编号。即使某一段只登记了入手，且所有牌都在同段移除，这些入手记录仍在输入中，该段仍计入。用 [`settlement_record::segment()`](../settlement_record/segment.md) 读取某条记录所属的段。

```cpp
std::size_t segment_count() const noexcept;
```
