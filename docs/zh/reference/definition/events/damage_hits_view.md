[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **damage_hits_view**

# givm::damage_hits_view

定义于头文件 `<givm/definition.hpp>`

一次 [`after_damage`](after_damage.md) 关联的 [`damage_hit`](damage_hit.md) 只读范围。可通过 `for (const auto& hit : event.hits)` 按命中顺序读取每一击。查看「由特定来源引发的第一次扩散」等条件时，对同一条记录同时检查 `source` 和 `reaction` 即可。

默认构造的视图为空。内置规则生成的通知中至少有一次命中。

## 成员类型

`iterator` 是只读前向迭代器，解引用得到 `const damage_hit&`。

## 成员函数

| 名称 | 说明 |
| --- | --- |
| [`begin`](damage_hits_view/begin.md) | 取得第一击的迭代器 |
| [`end`](damage_hits_view/end.md) | 取得尾后迭代器 |
| [`size`](damage_hits_view/size.md) | 汇总包含几次命中 |
| [`empty`](damage_hits_view/empty.md) | 检查是否为空 |
| [`front`](damage_hits_view/front.md) | 读取首击 |
| [`operator[]`](damage_hits_view/operator_at.md) | 按下标读取一击 |

## 使用期

视图借用当前调用的记录。在[整理函数](../../executor/settlement_fn.md)中生成的事件可在本次整理中读取和安排通知。整理过程中，写入新工作后仍可从视图取值，先前取得的命中引用可能失效。响应或历史更新时，应在当前调用内读取，需要留存的命中请复制其值。只复制事件、视图或迭代器不会延长记录的使用期。按编号继续响应时，从新一次传入的事件取得视图。
