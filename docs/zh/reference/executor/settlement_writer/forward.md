[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_writer](../settlement_writer.md) / **forward**

# givm::settlement_writer::forward

保留 [`record`](../settlement_record.md) 指定的工作，沿用其原始内容和投递方式。单播仍只通知指定实体，离场仍包含自身通知和普通广播。也可以用相同方式转发延迟效果、挑选请求和独立收尾。

记录须出自本次整理，且不能是原始命中。Debug 构建中传入原始命中会抛出 `std::invalid_argument`。

原始命中需先使用 [`make_after_damage`](make_after_damage.md) 合并或准备逐击通知。转发入手记录时不检查爆牌、段末状态或当前手牌。若希望沿用默认规则，只有在 `overflow` 为真或 [`record.in_hand_at_segment_end()`](../settlement_record/in_hand_at_segment_end.md) 为真时才转发。

[离场记录](../settlement_record_kind.md)的转发保留原有时序。若希望调整自身离场效果与全场通知的先后，可分开使用 [`send_removed`](send_removed.md) 和 [`broadcast`](broadcast.md)，或用 [`dispatch`](dispatch.md) 在选定响应者后再安排自身效果。

```cpp
void forward(settlement_record record);
```
