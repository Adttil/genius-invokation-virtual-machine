[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_writer](../settlement_writer.md) / **broadcast**

# givm::settlement_writer::broadcast

安排一次普通事件的[全场广播](../../definition/events.md#全场广播)，在轮到它执行时确定响应者。伤害通知使用 [`damage_summary`](../damage_summary.md) 指定数据，用 `defeated` 表达本次通知的击倒结果。

普通事件重载要求至少一种实体类别能[订阅](../../definition/subscribed_events.md)该事件。[例程调用](../../definition/events/this_routine_call.md)只能[单播](send.md)。`after_damage` 和 `this_character_defeated` 由专用操作生成，不能直接传入事件对象。

广播本身不执行附属清理、技能收尾、回合收尾或选出战检查。需要在击倒清理前确定响应者时，用 [`broadcast_with_defeat_cleanup`](broadcast_with_defeat_cleanup.md)。

```cpp
template<class TEvent>
    requires /* 可广播的普通事件，排除例程调用和两种伤害通知 */
void broadcast(const TEvent& event);

void broadcast(damage_summary summary, bool defeated = false);
```
