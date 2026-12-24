[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_writer](../settlement_writer.md) / **send_removed**

# givm::settlement_writer::send_removed

让已经离场或被舍弃的实体单独响应自身事件。例如，支援离场后仍可触发它的离场效果。该操作只安排自身响应，不移除实体、不更新历史，也不广播离场通知。

```cpp
template<class TId, class TEvent> // 匹配的实体 ID 与自身离场或舍弃事件
void send_removed(TId id, const TEvent& event);
```

| 实体 ID | 事件 |
| --- | --- |
| `attachment_id` | [`this_attachment_remove`](../../definition/events/this_attachment_remove.md) |
| `combat_status_id` | [`this_combat_status_remove`](../../definition/events/this_combat_status_remove.md) |
| `summon_id` | [`this_summon_remove`](../../definition/events/this_summon_remove.md) |
| `support_id` | [`this_support_remove`](../../definition/events/this_support_remove.md) |
| `hand_card_id` | [`this_hand_card_discard`](../../definition/events/this_hand_card_discard.md) |
| `deck_card_id` | [`this_deck_card_discard`](../../definition/events/this_deck_card_discard.md) |

通常直接[转发](forward.md)一条 `removal` 记录即可。下面用 [`dispatch`](dispatch.md) 展示支援离场的顺序。先选定场上的响应者，再处理离场支援自身的效果和历史摘要，最后通知仍有效的候选者。

```cpp
if (record.kind() == givm::settlement_record_kind::removal && record.holds<givm::support_removed>())
{
    output.dispatch(record.get<givm::support_removed>(), [&](auto& pending) {
        output.send_removed(record.recipient<givm::support_id>(), givm::this_support_remove{});
        pending.record_history();
    });
}
```
