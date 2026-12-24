[givm](../../reference.md) / [执行](../executor.md) / **settlement_writer**

# givm::settlement_writer

定义于头文件 `<givm/compile.hpp>`

[整理函数](settlement_fn.md)用它指定本次结算要执行哪些工作，按什么顺序执行。整理函数返回后才开始执行。嵌套结算完成后继续外层队列。

## 成员函数

| 名称 | 说明 |
| --- | --- |
| [`forward`](settlement_writer/forward.md) | 原样保留一项已有工作 |
| [`summarize_damage`](settlement_writer/summarize_damage.md) | 准备逐击或合并的伤害结果 |
| [`broadcast`](settlement_writer/broadcast.md) | 安排全场广播或伤害通知 |
| [`send`](settlement_writer/send.md) | 只通知指定实体 |
| [`clear_defeated_attachments`](settlement_writer/clear_defeated_attachments.md) | 独立安排击倒后的角色附属清理 |
| [`broadcast_with_defeat_cleanup`](settlement_writer/broadcast_with_defeat_cleanup.md) | 按清理前的响应顺序处理击倒 |
| [`check_active_characters`](settlement_writer/check_active_characters.md) | 在本次结算末尾检查是否需要重新选择出战 |

整理期间可以重复引用同一份输入记录。收尾与普通通知独立安排。若过滤某项广播，请一并考虑相应的收尾是否仍须执行。
