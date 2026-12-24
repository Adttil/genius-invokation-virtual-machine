[givm](../../reference.md) / [执行](../executor.md) / **response_filter**

# givm::response_filter

定义于头文件 `<givm/compile.hpp>`

选择哪些实体能够响应一次通知。例如，角色被击倒后，仍可让它的附属处理这次伤害。支援离场后，也可以让刚离场的支援处理自己的离场通知。

```cpp
enum class response_filter : std::uint8_t { active, valid, unconditional };
```

| 值 | 响应条件 |
| --- | --- |
| `active` | 实体有效，技能和附属还要求所属角色存活。默认值 |
| `valid` | 实体有效，所属角色可以已经被击倒 |
| `unconditional` | 即使实体已失效或所属角色已被击倒也允许响应 |

在广播中通过 [`responder_collector::add`](responder_collector/add.md) 逐个指定条件。单播时使用 [`settlement_writer::send`](settlement_writer/send.md)。三种取值都要求 ID 能在当前牌桌上定位到实体，且其定义订阅了该事件。广播在收集时和轮到候选者响应时都应用指定条件。单播在实际执行时判断。
