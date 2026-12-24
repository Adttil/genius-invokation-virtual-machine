[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_record](../settlement_record.md) / **retained**

# givm::settlement_record::retained

读取本段收尾时对入手记录作出的保留决定。爆牌和段末仍在接收方手中的牌为真，段末已转移或因其他原因失效的牌为假。这个结果不会因后续段的变化而重算。其他类别的记录总是返回真。

```cpp
bool retained() const noexcept;
```
