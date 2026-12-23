[givm](../../../../reference.md) / [执行](../../../executor.md) / [execution_view<selection>](../selection.md) / **options**

# givm::execution_view<execution_state::selection0>::options

定义于头文件 `<givm/runtime.hpp>`

```cpp
std::span<const routine_call> options() const noexcept(/* Release 为 true，Debug 为 false */);
```

读取本次挑选的全部候选。全权视图、当前需要做出选择的玩家和观众可以调用。

## 返回值

非空的[例程调用](../../../definition/routine_call.md)序列，顺序与命令提交的 [`options`](../../../definition/command_inputs/select_input.md) 一致。即使多个选项具有相同的例程 ID，也各自占一个位置。展示时可同时使用选项携带的定义 ID 和计数。

## 注意

返回的范围借用当前现场，开始推进后失效。若需保留候选，请在提交前复制。Debug 下，访问失效的视图会抛出 [`execution_view_error`](../../execution_view_error.md)。
