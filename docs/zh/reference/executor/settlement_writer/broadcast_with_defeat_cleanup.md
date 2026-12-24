[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_writer](../settlement_writer.md) / **broadcast_with_defeat_cleanup**

# givm::settlement_writer::broadcast_with_defeat_cleanup

为已经确认的一次击倒安排清理和伤害广播。轮到这项工作时，先确定 [`after_damage`](../../definition/events/after_damage.md) 的候选响应者、订阅定义和顺序，再[清理被击倒角色的附属](clear_defeated_attachments.md)，最后更新伤害历史并按原顺序通知仍有效的候选者。

例如，附属离场效果导致场上另一名角色被击倒并换人时，外层广播仍按换人前的顺序继续，响应者读取换人后的牌桌。此操作已包含附属清理和一次 `defeated == true` 的广播。是否在队尾检查出战仍由 [`check_active_characters`](check_active_characters.md) 单独安排。

```cpp
void broadcast_with_defeat_cleanup(damage_summary summary);
```
