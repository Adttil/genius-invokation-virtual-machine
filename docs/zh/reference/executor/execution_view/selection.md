[givm](../../../reference.md) / [执行](../../executor.md) / [execution_view](../execution_view.md) / **execution_view<selection>**

# givm::execution_view<execution_state::selection0>、givm::execution_view<execution_state::selection1>

定义于头文件 `<givm/runtime.hpp>`

```cpp
template<execution_state State, role Role>
requires (State == execution_state::selection0 || State == execution_state::selection1)
class execution_view<State, Role>;
```

结算到 [`select`](../../definition/commands/select.md) 请求时，指定玩家从候选[例程调用](../../definition/routine_call.md)中挑选一项。`selection0` 等待玩家 0，`selection1` 等待玩家 1。两者在普通模式和观察模式下都可能出现。

## 成员函数

| | |
| --- | --- |
| [`player`](selection/player.md) | 取得当前需要做出选择的玩家 |
| [`options`](selection/options.md) | 读取按输入顺序排列的候选 |
| [`selection_validate`](selection/selection_validate.md) | 检查下标是否在候选范围内 |
| [`select`](selection/select.md) | 提交一个候选下标并推进 |

## 身份与接口

通过 [`view_in<State, Role>()`](../executor/view_in.md) 取得对应身份的视图。全权视图和当前需要输入的玩家可以调用全部成员。观众可以读取候选并检查下标，不能提交。另一方玩家只可调用 `player()`。

卡牌效果要求挑选时使用本视图。开局或效果要求替换手牌时，使用[换牌视图](card_selection.md)或[开局换牌视图](initial_card_selection.md)。

## 参阅

| | |
| --- | --- |
| [`select` 示例](../../definition/commands/select.md#示例) | 创建候选并以玩家身份完成挑选 |
| [`selected`](../../definition/events/selected.md) | 所选例程结算后的全场通知 |
