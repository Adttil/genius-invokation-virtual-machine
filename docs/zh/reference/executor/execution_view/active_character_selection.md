[givm](../../../reference.md) / [执行](../../executor.md) / [执行视图](../execution_view.md) / **active_character_selection**

# givm::execution_view<execution_state::active_character_selection0>

定义于头文件 `<givm/runtime.hpp>`。

当出战角色被击倒且仍有存活角色可供选择时，请求该玩家重新选择出战。选择结果产生普通切人通知，完成后继续本次结算。

内置规则仅在本次结算有确认击倒时，于全部通知及派生响应结束后处理双方的出战角色。自定义规则可通过 [`ensure_active_characters_alive`](../settlement_writer/ensure_active_characters_alive.md) 指定处理时机。

| 成员 | 说明 |
| --- | --- |
| [`player`](active_character_selection/player.md) | 需要选择的玩家 |
| [`selection_validate`](active_character_selection/selection_validate.md) | 验证角色属于该玩家、有效、存活且生命非零 |
| [`select`](active_character_selection/select.md) | 提交选择并推进 |

未定义 `NDEBUG` 时，不合法输入抛出 `view_input_error`。允许复制暂停中的执行器和牌桌后分别选择。双方都需要选择时先请求玩家 0，再请求玩家 1；收齐答案之前不修改牌桌，之后按当前行动方优先的顺序逐个切换并处理各自通知。
