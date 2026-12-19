[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **end_segment**

# givm::end_segment

定义于头文件 `<givm/definition.hpp>`

```cpp
struct end_segment {};
```

结束当前程序段，使之后登记的后续工作属于下一段。

## 注意

段收尾处理濒死，确认本段的击倒结果及 [`after_damage`](../events/after_damage.md) 的通知顺序。后续段继续累计同一目标的伤害。已登记的普通通知和延迟程序留到结算点处理。需要在当前位置完成这些工作时，使用 [`settle`](settle.md)。

没有记录的空段不产生额外效果。普通效果（含延迟执行）和实际执行的预览效果在返回前自动完成末段及结算。初始化和回合根程序须使用 `settle` 明确完成其登记的后续工作。

立即效果共享外层段，不能包含 `end_segment` 或 `settle`。在 Debug 和 Release 的库编译中都返回 `effect_command_not_allowed` 诊断，不进入运行期检查。

## 参阅

| | |
| --- | --- |
| [`defer_program`](defer_program.md) | 向当前段登记延迟程序 |
| [`return_response`](return_response.md) | 返回下一响应编号或结束响应链 |
