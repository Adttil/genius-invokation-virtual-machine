[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **defer_routine_input**

# givm::defer_routine_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct defer_routine_input
{
    player_id player;
    effect_source_id source;
    routine_call call;
    action_targets targets{};
};
```

[`defer_routine`](../commands/defer_routine.md) 的动态输入。执行器保留调用参数，到结算时再读取当时的牌桌并调用例程。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `player` | [`player_id`](../../table/player_id.md) | 运行例程时使用的玩家 |
| `source` | [`effect_source_id`](../events/effect_source_id.md) | 发起调用的来源实体 |
| `call` | [`routine_call`](../routine_call.md) | 要调用的例程及参数 |
| `targets` | [`action_targets`](../events/action_target_id.md) | 传给例程的目标，默认无目标 |
