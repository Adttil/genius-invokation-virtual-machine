[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_writer](../settlement_writer.md) / **forward**

# givm::settlement_writer::forward

保留 [`record`](../settlement_record.md) 指定的工作，沿用其原始内容和投递方式。单播仍只通知指定实体，普通广播按[默认顺序](../../definition/events.md#全场广播)通知。也可以用相同方式转发延迟效果、挑选请求和独立收尾。

```cpp
void forward(settlement_record record);
```

记录须出自本次整理，且不能是原始命中。Debug 构建中传入原始命中会抛出 `std::invalid_argument`。

原始命中需先使用 [`make_after_damage`](make_after_damage.md) 合并或准备逐击通知。转发入手记录时不检查爆牌、段末状态或当前手牌。若希望沿用默认规则，只有在 `overflow` 为真或 [`record.in_hand_at_segment_end()`](../settlement_record/in_hand_at_segment_end.md) 为真时才转发。

离场和舍弃记录都属于普通广播。直接转发时，已离场实体不在默认名单中。要沿用内置规则的自身优先顺序，可改用 [`broadcast`](broadcast.md)，像下面这样把已离场的支援排在最前面。若希望自身效果先于历史更新，见 [`dispatch`](dispatch.md#先通知离场的支援)。

```cpp
if (record.holds<givm::support_removed>())
{
    output.broadcast(record.get<givm::support_removed>(),
        [](givm::responder_collector<givm::support_removed>& responders) {
            responders.add(responders.event().support, givm::response_filter::unconditional);
            responders.add_default();
        });
}
```
