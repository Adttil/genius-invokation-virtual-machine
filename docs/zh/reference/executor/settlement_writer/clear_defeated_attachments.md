[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_writer](../settlement_writer.md) / **clear_defeated_attachments**

# givm::settlement_writer::clear_defeated_attachments

安排清理被击倒角色的附属。传入本次整理生成、对应这次击倒的 [`after_damage`](../../definition/events/after_damage.md)。逐个处理目标角色的附属。每个附属失效后，先接收 [`this_character_defeated`](../../definition/events/this_character_defeated.md) 和自身离场通知，再广播普通离场通知。此调用本身不安排伤害广播或[检查出战](check_active_characters.md)。

```cpp
void clear_defeated_attachments(const after_damage& event);
```

若随后调用 [`output.broadcast(event)`](broadcast.md)，本次伤害的候选响应者将在清理后确定。若要在清理之前确定候选者及顺序，请在 [`dispatch`](dispatch.md#击倒时的顺序) 的中间工作中安排清理。
