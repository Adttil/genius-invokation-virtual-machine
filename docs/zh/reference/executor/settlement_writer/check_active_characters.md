[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_writer](../settlement_writer.md) / **check_active_characters**

# givm::settlement_writer::check_active_characters

请求执行器在本次队列及其派生工作完成后检查双方当前的出战角色。届时若角色已经复苏或出战者已经改变，按最新牌桌决定是否请求输入。若双方都需要选择，先收齐双方选择，再按当前行动方、另一方的顺序逐个切换并处理通知。

多次调用只在队尾检查一次。内置规则仅在本次结算有确认击倒时安排检查。无击倒的子结算不会为父结算提前请求选择。

```cpp
void check_active_characters() noexcept;
```
