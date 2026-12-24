[givm](../../reference.md) / [执行](../executor.md) / **settlement_writer**

# givm::settlement_writer

定义于头文件 `<givm/compile.hpp>`

[整理函数](settlement_fn.md)用它指定本次结算要执行哪些工作，按什么顺序执行。整理函数返回后才开始执行。嵌套结算完成后继续外层队列。

## 成员函数

| 名称 | 说明 |
| --- | --- |
| [`forward`](settlement_writer/forward.md) | 原样保留一项已有工作 |
| [`make_after_damage`](settlement_writer/make_after_damage.md) | 由一击或多击生成伤害后事件，包含击倒结果 |
| [`make_after_damage_without_defeat`](settlement_writer/make_after_damage_without_defeat.md) | 只汇总命中，留待各段设置本段的击倒结果 |
| [`broadcast`](settlement_writer/broadcast.md) | 安排一次广播，更新历史后依次通知选中的实体 |
| [`dispatch`](settlement_writer/dispatch.md) | 在选定响应者和通知它们之间安排其他工作 |
| [`record_history`](settlement_writer/record_history.md) | 单独安排一次历史摘要更新 |
| [`send`](settlement_writer/send.md) | 只通知一个指定实体 |
| [`send_removed`](settlement_writer/send_removed.md) | 只通知已经离场或被舍弃的实体自身 |
| [`clear_defeated_attachments`](settlement_writer/clear_defeated_attachments.md) | 独立安排击倒后的角色附属清理 |
| [`check_active_characters`](settlement_writer/check_active_characters.md) | 在本次结算末尾检查是否需要重新选择出战 |

整理期间可以重复引用同一份输入记录。收尾与普通通知独立安排。若过滤某项广播，请一并考虑相应的收尾是否仍须执行。

安排 [`after_damage`](../definition/events/after_damage.md) 的通知、历史更新或附属清理时，使用本次整理中 `make_after_damage`、`make_after_damage_without_defeat` 生成的事件或它们通过 [`with_defeated`](../definition/events/after_damage/with_defeated.md) 返回的事件。Debug 构建中传入未关联本次结算命中的事件会抛出 `std::invalid_argument`。
