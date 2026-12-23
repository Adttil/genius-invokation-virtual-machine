[givm](../../../../reference.md) / [执行](../../../executor.md) / [execution_view<selection>](../selection.md) / **select**

# givm::execution_view<execution_state::selection0>::select

定义于头文件 `<givm/runtime.hpp>`

```cpp
template<class TRandom>
execution_state select(
    const definition_library& library, table& card_table, TRandom& random,
    std::size_t index
) const;
```

提交玩家选择的候选下标并推进对局。仅全权视图和当前需要做出选择的玩家提供此操作。

## 模板参数

| | |
| --- | --- |
| `TRandom` | 非 `const`、非 `volatile` 的可调用对象类型，无参数调用结果可隐式转换为 `std::uint32_t` |

## 参数

| | |
| --- | --- |
| `library` | 本次对局使用的定义库 |
| `card_table` | 当前对局的牌桌 |
| `random` | 推进时使用的随机源，以左值传入 |
| `index` | [`options()`](options.md) 中从 0 开始的候选下标 |

## 返回值

下一处 [`execution_state`](../../execution_state.md)。所选例程可能再次要求输入，即使返回相同状态，也必须重新取得视图。

## 注意

提交前可以用 [`selection_validate`](selection_validate.md) 检查下标。Debug 下，视图失效时抛出 [`execution_view_error`](../../execution_view_error.md)，下标越界时抛出 [`view_input_error<view_index_out_of_range>`](../../view_input_error.md)。此时[错误原因](../../view_input_error_reason.md#givmview_index_out_of_range)中的 `field` 为 `"options"`，可以修正下标后重新提交。Release 下调用方须保证输入合法。

提交后执行所选例程。它及其派生效果全部结算完毕后才广播 [`selected`](../../../definition/events/selected.md)。
