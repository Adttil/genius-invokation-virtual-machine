[givm](../../../reference.md) / [执行](../../executor.md) / [responder_collector](../responder_collector.md) / **event**

# givm::responder_collector::event

读取本次广播的事件。例如，收集 [`after_damage`](../../definition/events/after_damage.md) 的响应者时，可用 `event().target.player_id()` 确定受伤角色所属的玩家。

```cpp
const TEvent& event() const noexcept;
```
