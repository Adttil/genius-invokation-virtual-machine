[givm](../../../../reference.md) / [执行](../../../executor.md) / [execution_view<selection>](../selection.md) / **player**

# givm::execution_view<execution_state::selection0>::player

定义于头文件 `<givm/runtime.hpp>`

```cpp
static constexpr player_id player() noexcept;
```

取得应当提交本次挑选的玩家。所有身份都可以读取。

## 返回值

`selection0` 返回 `player_id{ 0 }`，`selection1` 返回 `player_id{ 1 }`。该玩家由 [`select_input::player`](../../../definition/command_inputs/select_input.md) 指定，可能与当前行动玩家不同。
