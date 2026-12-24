[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_record](../settlement_record.md) / **in_hand_at_segment_end**

# givm::settlement_record::in_hand_at_segment_end

查看[入手记录](../settlement_record_kind.md)中的手牌在该段结束时是否仍在接收方手中。爆牌、同段转移或移除都返回假。其他类别的记录也返回假。后续段和通知过程中发生的变化不会改写这个结果。

```cpp
bool in_hand_at_segment_end() const noexcept;
```

例如，抽到一张牌后在同段将它舍弃。此时 `in_hand_at_segment_end()` 和 [`card_drawn::overflow`](../../definition/events/card_drawn.md) 均为假。若是抽牌时手牌已满，前者为假，后者为真。

[`official_settlement` 和 `unmerged_settlement`](../settlement_fn.md#内置函数) 在两项中至少一项为真时通知。`chronological_settlement` 通知每次入手。自定义整理时可直接[转发](../settlement_writer/forward.md)，也可按这两项事实自行筛选。
