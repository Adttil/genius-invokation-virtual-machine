[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **skip_action**

# givm::skip_action

定义于头文件 `<givm/definition.hpp>`

让一方跳过下一次行动机会，默认影响对方。当前正在执行的行动会正常完成。

```cpp
struct skip_action
{
    using error_type = skip_action_error;

    relative_player player = relative_player::opponent;
};
```

命令将指定玩家的 [`player_state::skip_action`](../../table/player_state.md) 设为真。多次设置同一玩家的标记只跳过一次。[`player`](relative_player.md) 以当前效果的本方为准，命令不消费动态输入。

[`begin_action`](begin_action.md) 每次确定行动玩家时才消耗该玩家的标记。被跳过的一方没有行动开始通知、行动前响应、替代行动或输入机会。对方重新获得行动机会，按通常顺序处理行动前响应。

例如，本方通过快速行动使对方跳过下一次行动。本方仍可继续行动，直到一次战斗行动交出行动权时才消耗对方的标记。此后本方获得新的行动机会。

已经宣布结束的一方不会消耗标记，标记可保留到下一回合。若仅剩一方可行动，该方跳过一次后仍由自己行动。若双方均可行动且都带有标记，依次各跳过一次后由原定玩家行动。

## 编译检查

若 `player` 超出 `self`、`opponent` 的取值范围，编译返回 `skip_action_error`，其中 `cause` 为 `reason::invalid_player`，`value` 为无效的枚举值。
