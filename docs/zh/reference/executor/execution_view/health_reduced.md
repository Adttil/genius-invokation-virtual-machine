[givm](../../../reference.md) / [执行](../../executor.md) / [执行视图](../execution_view.md) / **health_reduced**

# 扣血观察

观察模式下每次实际扣血后的现场。`source()`、`target()`、`value()`、`type()`、`flags()` 和 `reaction()` 提供本击结果。`reaction()` 返回 `optional_reaction_id`。`resume` 继续执行元素反应后续效果及随后命令。

角色生命为零时仍可能存活并等待段收尾的濒死广播。[`after_damage`](../../definition/events/after_damage.md) 在结算点按整理规则通知。首击最终伤害为 0 时不会产生扣血观察，但仍有逐击记录。
