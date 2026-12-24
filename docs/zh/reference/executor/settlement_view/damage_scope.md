[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_view](../settlement_view.md) / **damage_scope**

# givm::settlement_view::damage_scope

取得 [`settle::damage`](../../definition/commands/settle.md) 指定的[汇总范围](../../definition/damage_summary_scope.md)。隐式结算点采用 `damage_summary_scope::settlement`。自定义整理函数可用它决定哪些命中放入同一份汇总。

```cpp
damage_summary_scope damage_scope() const noexcept;
```
