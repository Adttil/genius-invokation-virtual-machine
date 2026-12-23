[givm](../../../reference.md) / [执行](../../executor.md) / [handle_context](../handle_context.md) / **entity**

# givm::handle_context::entity

定义于头文件 `<givm/definition_source.hpp>`

```cpp
const TEntity& entity() const noexcept;
```

取得正在响应当前事件的实体，用于查看自身状态和所属玩家。

## 返回值

上下文持有的只读实体视图。类型由 [`handle_context<TEntity>`](../handle_context.md) 的模板参数确定。

处理 [`this_routine_call`](../../definition/events/this_routine_call.md) 时，返回调用指定的 [`player_view`](../../table/player_view.md)。用 `entity().id()` 取得玩家 ID，用 `event.source` 读取发起调用的实体。

## 注意

视图反映当前牌桌。[广播](../../definition/events.md)收集响应者后，若该实体已更换定义，`entity().definition_id()` 返回新定义 ID，本次响应仍由原定义执行。

返回的引用只在本次响应上下文存活期间有效；实体视图本身不拥有牌桌。视图的存活要求见[实体的身份与访问](../../table/entity_access.md)。
