[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_record](../settlement_record.md) / **segment**

# givm::settlement_record::segment

取得本条记录所在的段编号，从零开始。不同结算点各自编号。当前输入中的段数见 [`segment_count()`](../settlement_view/segment_count.md)。

```cpp
std::size_t segment() const noexcept;
```
