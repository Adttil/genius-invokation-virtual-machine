[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **support_state_changed**

# givm::support_state_changed

定义于头文件 `<givm/definition.hpp>`

```cpp
struct support_state_changed
{
    static constexpr event_category category = event_category::normal;
    const support_id support;
    const support_state previous;
    const support_state current;
};
```

支援状态写入后的全场通知。[`set_support_state`](../commands/set_support_state.md) 和 [`modify_support_state`](../commands/modify_support_state.md) 写入状态后，先登记支援的 [`this_support_state_change`](this_support_state_change.md)，再登记本事件。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `support` | [`const support_id`](../../table/support_id.md) | 本次写入的支援 |
| `previous` | [`const support_state`](../../table/support_state.md) | 写入前的状态 |
| `current` | [`const support_state`](../../table/support_state.md) | 本次实际写入的状态 |

## 注意

即使写入前后数值相同，命令也登记本事件。只关心计数增加的响应可判断 `event.current.count > event.previous.count`。

同一支援连续写入多次时，每条通知都保留对应的前后状态。要读取响应时的状态，请使用 `context.table()[event.support].state()`。支援可能已在自身响应中离场，要求其仍在场的效果应先检查有效性。
