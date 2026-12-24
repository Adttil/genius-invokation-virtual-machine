[givm](../../reference.md) / [执行](../executor.md) / **collect_fn**

# givm::collect_fn

定义于头文件 `<givm/compile.hpp>`

决定谁会收到某次普通事件广播，以及它们的响应顺序。例如，可让受伤角色一方优先响应 [`after_damage`](../definition/events/after_damage.md)，也可只通知这方的召唤物。

```cpp
template<class TEvent>
using collect_fn = void (*)(responder_collector<TEvent>&);
```

作为 [`broadcast`](settlement_writer/broadcast.md) 或 [`dispatch`](settlement_writer/dispatch.md) 的最后一个参数传入。省略时按[全场广播](../definition/events.md#全场广播)顺序选定双方的响应者。传入时，执行器在这次广播实际开始时调用该函数。函数通过 [`responder_collector`](responder_collector.md) 按顺序添加候选者。

```cpp
void target_side_first(givm::responder_collector<givm::after_damage>& responders)
{
    auto player = responders.event().target.player_id();
    responders.add_default(player);
    responders.add_default(givm::other_player(player));
}
```

收集函数只选择实体。[历史摘要](../definition/history_summary.md)由广播或整理函数另行更新。
