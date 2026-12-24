[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_writer](../settlement_writer.md) / **ensure_active_characters_alive**

# givm::settlement_writer::ensure_active_characters_alive

安排双方为被击倒的出战角色[重新选择出战](../execution_view/active_character_selection.md)。执行到这里时按最新牌桌处理。尚未指定出战角色，或当前出战角色存活时，该方无需选择。使用 [`defeat_rule::none`](../defeat_rule.md) 且一方已无存活角色时，跳过该方。

```cpp
void ensure_active_characters_alive();
```

若双方都需要选择，先收齐双方选择，再按当前行动方、另一方的顺序逐个切换并处理通知。全部完成后继续执行排在后面的工作。

每次调用都在当前位置安排一次处理。例如在两次伤害广播之间调用，第二次广播开始前就会完成所需的换人。三种[内置整理函数](../settlement_fn.md)仅在本次结算有确认击倒时于队尾安排一次。无击倒的子结算不会为父结算提前请求选择。
