[givm](../../../reference.md) / [执行](../../executor.md) / [responder_collector](../responder_collector.md) / **add**

# givm::responder_collector::add

将一个实体追加到本次广播的候选名单。接受当前牌桌的实体 ID 或只读实体视图，该实体类别须能[订阅](../../definition/subscribed_events.md)本事件。

```cpp
template<class T> // 可订阅 TEvent 的实体视图
void add(T entity, response_filter filter = response_filter::active);

template<class TId> // 可订阅 TEvent 的实体 ID
void add(TId id, response_filter filter = response_filter::active);
```

[`filter`](../response_filter.md) 决定是否要求实体有效、所属角色存活。默认跳过失效实体以及被击倒角色的技能和附属。定义未订阅事件时，任何取值都不会将它加入名单。每次添加都保留自己的位置。同一实体重复添加时，可以多次响应。

例如，以下收集函数只让受伤角色一方的召唤物响应。

```cpp
void summons_only(givm::responder_collector<givm::after_damage>& responders)
{
    auto player = responders.event().target.player_id();
    for (auto summon : responders.table()[player].summons())
        responders.add(summon);
}
```
