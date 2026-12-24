[givm](../../reference.md) / [定义](../definition.md) / **damage_summary_scope**

# givm::damage_summary_scope

定义于头文件 `<givm/definition.hpp>`

决定一次 [`settle`](commands/settle.md) 中同一目标的多次命中在哪个范围内合并。

| 值 | [`official_settlement`](../executor/settlement_fn.md) 的行为 |
| --- | --- |
| `settlement` | 共享本次结算对该目标的全部命中。默认值 |
| `segment` | 仅合并当前段对该目标的命中 |

两种取值都保留每段每个目标一次通知的规则。每次击倒仍归属于确认击倒的段。两个逐击通知的内置整理函数都忽略本选项。
