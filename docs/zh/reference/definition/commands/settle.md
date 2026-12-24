[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **settle**

# givm::settle

定义于头文件 `<givm/definition.hpp>`

在这里完成已登记的后续工作，再继续执行命令。同一个效果可以多次结算。连续写入多条 [`end_segment`](end_segment.md) 时，每段各自确认击倒，在本命令处统一安排后续通知。

```cpp
struct settle
{
    using error_type = settle_error;
    damage_summary_scope damage = damage_summary_scope::settlement;
};
```

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `damage` | [`damage_summary_scope`](../damage_summary_scope.md) | 本次结算在合并伤害时采用的范围。只影响当前结算点 |

## 注意

先结束当前段，再调用 [`compile_options::settlement`](../../executor/settlement_fn.md) 指定的整理函数，最后依次执行整理结果。任何延迟效果及其派生工作都完整结束后才继续下一项。需要输入时执行器暂停，恢复后继续已有队列。

默认规则让同一目标在本次结算的各段 [`after_damage`](../events/after_damage.md) 共享汇总。使用 `settle{ .damage = damage_summary_scope::segment }` 时，各段只计算本段的命中。结算完成后从新段开始记录。

即使没有原始记录也调用一次整理函数。普通效果（含延迟执行）和实际执行的预览效果在返回前有一个独立的隐式结算点，使用默认汇总范围。若返回前紧邻一条显式 `settle`，两个结算点各自调用一次整理函数。初始化、回合等根程序需显式安排结算。段收尾已经结束对局时，不再整理和执行后续通知。

立即效果共享外层段，不能包含 `end_segment` 或 `settle`。在 Debug 和 Release 的库编译中都返回 `effect_command_not_allowed` 诊断，不进入运行期检查。

## 编译检查

`settle::error_type` 是 `settle_error` 的别名。若 `damage` 超出 [`damage_summary_scope`](../damage_summary_scope.md) 的取值范围，编译返回 `settle_error`，其 `value` 保存传入值。

## 参阅

| | |
| --- | --- |
| [`end_segment`](end_segment.md) | 结束当前段而不立即执行后续工作 |
| [`defer_effect`](defer_effect.md) | 登记稍后执行的效果 |
| [`defer_routine`](defer_routine.md) | 登记结算时调用的例程 |
| [`select`](select.md) | 登记结算时由玩家挑选的例程调用 |
