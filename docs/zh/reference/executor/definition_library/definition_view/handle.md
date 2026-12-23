[givm](../../../../reference.md) / [执行](../../../executor.md) / [definition_library](../../definition_library.md) / [definition_view](../definition_view.md) / **handle**

# givm::definition_library::definition_view::handle

定义于头文件 `<givm/runtime.hpp>`

```cpp
template<class TEvent, class TView>
    requires (TEvent::category != event_category::preview)
effect<TEvent::category> handle(
    TEvent& event, handle_context<TView, TEvent::category>& context,
    std::uint32_t response_index = 0) const;

template<class TEvent, class TView>
    requires (TEvent::category == event_category::preview)
preview_effect handle(TEvent& event, preview_handle_context<TView>& context) const;
```

请求该定义为一个实体响应当前事件。响应通过提供的调用对象提交后续效果。

## 模板参数

| | |
| --- | --- |
| `TEvent` | 当前事件类型 |
| `TView` | 该定义类别对应的只读实体 view，[例程](../../../definition/source_protocol.md#例程)使用 `player_view` |

## 参数

| | |
| --- | --- |
| `event` | 要响应的事件，可修改的成员用于反馈本次事件的调整 |
| `context` | 执行器提供的 [`handle_context<TView>`](../../handle_context.md)，持有该定义类别对应的响应实体 |
| `response_index` | 普通与立即响应的编号，首轮为 0；预览重载没有此参数 |

## 返回值

响应返回的后续效果入口；没有后续效果时为空入口。

返回入口的调试检查与 [`definition_library::handle`](../handle.md#调试检查) 相同。

## 注意

[`can_handle<TEvent, TView::category>()`](can_handle.md) 须为 `true`。实体、牌桌与定义视图须使用配套定义库，响应者遵守[定义源协议](../../../definition/source_protocol.md)中的调用与输入约定。
