[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **end_segment**

# givm::end_segment

定义于头文件 `<givm/definition.hpp>`

```cpp
struct end_segment {};
```

结束当前程序段，使之后登记的后续工作属于下一段。

## 注意

段收尾处理濒死、确认本段击倒并确定保留哪些入手记录。逐击记录和其他后续工作保留到 [`settle`](settle.md) 再整理。这里不调用整理函数。

没有记录的空段不产生额外效果。普通效果（含延迟执行）和实际执行的预览效果在返回前自动完成末段及结算。初始化和回合根程序须使用 `settle` 明确完成其登记的后续工作。

立即效果共享外层段，不能包含 `end_segment` 或 `settle`。在 Debug 和 Release 的库编译中都返回 `effect_command_not_allowed` 诊断，不进入运行期检查。

## 参阅

| | |
| --- | --- |
| [`defer_effect`](defer_effect.md) | 向当前段登记延迟效果 |
| [`return_response`](return_response.md) | 返回下一响应编号或结束响应链 |
