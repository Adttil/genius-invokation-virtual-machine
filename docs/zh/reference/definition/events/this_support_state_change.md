[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **this_support_state_change**

# givm::this_support_state_change

定义于头文件 `<givm/definition.hpp>`

支援收到的自身状态修改通知。[set_support_state](../commands/set_support_state.md) 和 [modify_support_state](../commands/modify_support_state.md) 写入状态后，将通知加入混合队列。结算时仅交给原实体。若它已离场，则跳过通知。若在通知开始前[更换了支援定义](../commands/set_support_definition.md)，按新定义判断和执行响应。

```cpp
struct this_support_state_change
{
    static constexpr event_category category = event_category::normal;
    const support_state previous;
    const support_state current;
};
```

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `previous` | `const support_state` | 本次修改前的状态 |
| `current` | `const support_state` | 本次实际写入的状态 |

`previous` 和 `current` 记录这一次写入前后的状态。响应时若要读取此刻的状态，请使用实体的 `state()`，它可能已被后续命令修改。

即使本次写入未改变数值，命令也会登记自身通知。在自身通知之后，另有一次 [`support_state_changed`](support_state_changed.md) 全场广播。两项通知都携带本次写入的前后状态。

层数或本回合次数为零时，定义可调用移除自身的效果，也可保留实体。每回合次数重置由定义响应适当的回合事件完成。
