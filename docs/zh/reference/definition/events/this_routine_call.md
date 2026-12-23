[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **this_routine_call**

# givm::this_routine_call

定义于头文件 `<givm/definition.hpp>`

```cpp
struct this_routine_call
{
    static constexpr event_category category = event_category::normal;
    const routine_call call;
    const effect_source_id source;
    const action_targets targets{};
};
```

执行器调用指定[例程](../routine_call.md)时发送的普通事件。[`select`](../commands/select.md) 提交选择后和 [`defer_routine`](../commands/defer_routine.md) 结算到请求时，都通过该事件执行例程。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `call` | [`const routine_call`](../routine_call.md) | 本次实际采用的例程及其参数 |
| `source` | [`const effect_source_id`](effect_source_id.md) | 请求登记时指定的来源 |
| `targets` | [`const action_targets`](action_target_id.md) | 请求登记时指定的目标 |

## 响应

只有 `call.routine` 指向的定义处理本次调用。它通过 [`handle_context<player_view>`](../../executor/handle_context.md) 取得指定玩家，`context.entity().id()` 即该玩家的 ID。来源实体可以在请求处理前离场。若效果要求来源或目标仍有效，例程应在处理时检查。

例程按普通响应独立结算。首次响应编号为 0，返回 [`return_response`](../commands/return_response.md) 指定的后续编号时，继续由同一例程处理本次调用。通过挑选发起的调用在全部响应结束后才广播 [`selected`](selected.md)。
