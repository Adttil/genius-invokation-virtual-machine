[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **defer_routine**

# givm::defer_routine

定义于头文件 `<givm/definition.hpp>`

```cpp
struct defer_routine
{
    using error_type = defer_routine_error;
    using input_type = defer_routine_input;
};
```

在当前段的混合队列中登记一次[例程调用](../routine_call.md)。轮到该请求时，执行器直接向指定例程发送 [`this_routine_call`](../events/this_routine_call.md)。例程读取当时的牌桌，完成响应及其派生结算后，执行器继续处理外层队列。

## 成员类型

| | |
| --- | --- |
| `input_type` | [`defer_routine_input`](../command_inputs/defer_routine_input.md)，指定玩家、来源、例程调用和目标 |
| `error_type` | [`defer_routine_error`](#编译检查)，本命令的编译检查错误 |

## 使用时机

例如，同一效果连续登记两次冒险。第一次冒险可能让已有地点完成任务并离场。第二次调用例程时，若地点仍在场，就增加它的经验。若已离场，就用 [`select`](select.md) 发起新的地点挑选。两次调用分别根据处理时的牌桌决定下一步。

直接调用例程本身不等待玩家，也不发送 [`selected`](../events/selected.md)。例程中的挑选命令仍按各自的流程等待并发送通知。

若登记时已经确定要执行的效果入口和全部参数，可以使用 [`defer_effect`](defer_effect.md)。需要在处理时由定义选择入口或重新计算参数时，使用本命令。

## 编译检查

本命令只接受动态输入。初始化或回合根流程使用本命令时，编译报告 `defer_routine_error`，其 `cause` 为 `defer_routine_error::reason::dynamic_input_in_root`。
