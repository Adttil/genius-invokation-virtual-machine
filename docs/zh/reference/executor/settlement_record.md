[givm](../../reference.md) / [执行](../executor.md) / **settlement_record**

# givm::settlement_record

定义于头文件 `<givm/compile.hpp>`

[整理函数](settlement_fn.md)读取的一条原始记录。记录同时描述事件的内容和投递方式。例如，回合结束时的全场广播与指定召唤物的结束阶段单播都使用 `round_ended`，`kind()` 可以区分它们。

## 成员函数

| 名称 | 说明 |
| --- | --- |
| [`segment`](settlement_record/segment.md) | 确定记录属于哪一段 |
| [`kind`](settlement_record/kind.md) | 区分通知、命中、收尾等工作 |
| [`holds<T>`](settlement_record/holds.md) | 判断记录是否携带指定类型的数据 |
| [`get<T>`](settlement_record/get.md) | 读取指定类型的数据 |
| [`in_hand_at_segment_end`](settlement_record/in_hand_at_segment_end.md) | 查看段末该次入手的牌是否仍在接收方手上 |
| [`recipient<TId>`](settlement_record/recipient.md) | 取得单播或离场的目标实体 |

记录只在本次整理期间有效。用 [`forward`](settlement_writer/forward.md) 保留一条现有工作，或用 [`make_after_damage`](settlement_writer/make_after_damage.md) 为一次或多次命中准备伤害通知。
