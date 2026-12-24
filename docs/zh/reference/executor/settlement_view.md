[givm](../../reference.md) / [执行](../executor.md) / **settlement_view**

# givm::settlement_view

定义于头文件 `<givm/compile.hpp>`

[整理函数](settlement_fn.md)接收的只读输入。可查看从上个结算点起登记的记录、所属段，以及末段收尾后的牌桌。各段的伤害和已执行的状态变更都已生效，记录仍按登记顺序排列。

## 成员函数

| 名称 | 说明 |
| --- | --- |
| [`table`](settlement_view/table.md) | 读取当前牌桌 |
| [`library`](settlement_view/library.md) | 查询本场使用的定义库 |
| [`damage_scope`](settlement_view/damage_scope.md) | 读取本次结算点选择的伤害汇总范围 |
| [`segment_count`](settlement_view/segment_count.md) | 取得本次记录的段数 |
| [`records`](settlement_view/records.md) | 遍历原始记录 |

输入视图、记录及迭代器只在本次整理函数调用期间有效。写入 [`settlement_writer`](settlement_writer.md) 的新工作不会出现在此次输入中。
