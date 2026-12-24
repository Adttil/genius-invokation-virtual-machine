[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_record](../settlement_record.md) / **kind**

# givm::settlement_record::kind

查看本条记录的[工作类别](../settlement_record_kind.md)。例如，`record.kind() == settlement_record_kind::damage` 表示一次尚待整理的原始命中。

```cpp
settlement_record_kind kind() const noexcept;
```
