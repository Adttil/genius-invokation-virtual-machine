[givm](../../reference.md) / [定义](../definition.md) / **routine_call**

# givm::routine_call

定义于头文件 `<givm/definition.hpp>`

```cpp
struct routine_call
{
    routine_definition_id routine;
    routine_argument_id definition{};
    std::uint32_t counter = 0;
};
```

一次例程调用。[`select`](commands/select.md) 让玩家在一组调用中挑选一个，[`defer_routine`](commands/defer_routine.md) 直接登记指定调用。两种方式都在结算到请求时，由例程定义处理 [`this_routine_call`](events/this_routine_call.md)。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `routine` | [`routine_definition_id`](../table/routine_definition_id.md) | 执行本次调用的例程定义 |
| `definition` | [`routine_argument_id`](routine_argument_id.md) | 供例程使用的一项定义，默认留空 |
| `counter` | `std::uint32_t` | 由例程解释的数值，默认是 0 |

## 注意

例程 ID 和非空的定义参数须属于当前定义库，来源和非空目标须属于当前牌桌，允许引用已移除的实体。执行命令时，Debug 构建检查这些 ID 是否在范围内，越界时抛出 [`command_input_error`](../executor/command_input_error.md)。

例如，给玩家挑选一张牌加入手牌时，所有选项都可使用同一个生成手牌的例程，各自用 `definition` 指定要生成的卡牌定义。另一个例程可以用 `definition` 指定召唤物，用 `counter` 指定可用次数。定义参数接受的类别和计数含义由调用方与例程约定。

调用所用的玩家、来源和目标由 [`select_input`](command_inputs/select_input.md) 或 [`defer_routine_input`](command_inputs/defer_routine_input.md) 一并提供。列出候选时不会创建牌桌实体。

定义源如何声明和使用例程见[定义源协议](source_protocol.md#例程)。完整示例见 [`select`](commands/select.md#示例)。
