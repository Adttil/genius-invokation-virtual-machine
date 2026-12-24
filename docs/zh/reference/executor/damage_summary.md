[givm](../../reference.md) / [执行](../executor.md) / **damage_summary**

# givm::damage_summary

定义于头文件 `<givm/compile.hpp>`

整理函数为同一角色选取的一组命中。使用 [`summarize_damage`](settlement_writer/summarize_damage.md) 构造一次汇总后，可以在不同段多次安排通知，每次各自指定是否击倒。响应者收到的 [`after_damage`](../definition/events/after_damage.md) 提供首击来源、总值和原始命中。

`damage_summary` 仅供本次整理使用。单独创建汇总不发送通知，须按预定顺序调用 [`broadcast`](settlement_writer/broadcast.md) 或 [`broadcast_with_defeat_cleanup`](settlement_writer/broadcast_with_defeat_cleanup.md)。
