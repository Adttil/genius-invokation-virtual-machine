[givm](../../../../reference.md) / [执行](../../../executor.md) / [execution_view<selection>](../selection.md) / **selection_validate**

# givm::execution_view<execution_state::selection0>::selection_validate

定义于头文件 `<givm/runtime.hpp>`

```cpp
bool selection_validate(std::size_t index) const noexcept(/* Release 为 true，Debug 为 false */);
```

检查拟提交的候选下标。全权视图、当前需要做出选择的玩家和观众可以调用。

## 参数

| | |
| --- | --- |
| `index` | 从 0 开始的候选下标 |

## 返回值

当 `index < options().size()` 时返回 `true`，否则返回 `false`。

## 注意

本操作不会提交选择、推进执行或调用随机源。它只检查候选下标，例程执行时是否产生效果由定义和当时的牌桌决定。Debug 下，访问失效的视图会抛出 [`execution_view_error`](../../execution_view_error.md)。
