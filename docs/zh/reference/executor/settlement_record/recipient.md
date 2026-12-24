[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_record](../settlement_record.md) / **recipient**

# givm::settlement_record::recipient

读取单播所指定的响应者。模板参数必须与该实体的 ID 类型相符。例如向指定召唤物发送的 `round_ended` 可以使用 `record.recipient<summon_id>()`。[延迟例程](../../definition/commands/defer_routine.md)的单播接收者为 `player_id`。

离场和舍弃属于广播。可在 [`get<T>()`](get.md) 返回的事件中读取对应的实体 ID，例如 `record.get<support_removed>().support`。

Debug 构建中，记录没有接收者或接收者类别不匹配时抛出 `std::invalid_argument`。

```cpp
template<class TId> requires std::same_as<TId, entity_id<TId::category>>
TId recipient() const;
```
