[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_writer](../settlement_writer.md) / **clear_defeated_attachments**

# givm::settlement_writer::clear_defeated_attachments

安排清理被击倒角色的附属。每个附属依次失效、接收 [`this_character_defeated`](../../definition/events/this_character_defeated.md) 和自身离场通知，再广播普通离场通知。此调用本身不安排伤害广播。

若随后调用 `output.broadcast(summary, true)`，本次伤害的候选响应者将在清理后确定。若要在清理之前确定候选顺序，请改用 [`broadcast_with_defeat_cleanup`](broadcast_with_defeat_cleanup.md)。

```cpp
void clear_defeated_attachments(damage_summary summary);
```
