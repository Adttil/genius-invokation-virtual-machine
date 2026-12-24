[givm](../../../reference.md) / [执行](../../executor.md) / [responder_collector](../responder_collector.md) / **add_default**

# givm::responder_collector::add_default

按[全场广播](../../definition/events.md#全场广播)的默认顺序追加候选响应者。传入玩家时只追加该方，省略玩家时先追加当前行动方，再追加另一方。

```cpp
void add_default(player_id player);
void add_default();
```

按 [`response_filter::active`](../response_filter.md) 选择实体。可以按需要依次调用两次单方版本，例如[让受伤方优先响应](../collect_fn.md)。每次调用都会在已有名单后继续追加，不排除已添加的实体。
