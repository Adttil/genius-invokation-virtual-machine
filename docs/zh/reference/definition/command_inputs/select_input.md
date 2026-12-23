[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **select_input**

# givm::select_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct select_input
{
    player_id player;
    effect_source_id source;
    std::span<const routine_call> options;
    action_targets targets{};
};
```

[`select`](../commands/select.md) 的动态输入。一次挑选内的所有候选共用玩家、来源和目标。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `player` | [`player_id`](../../table/player_id.md) | 做出选择并执行所选例程的玩家 |
| `source` | [`effect_source_id`](../events/effect_source_id.md) | 引发本次挑选的实体 |
| `options` | `std::span<const routine_call>` | 按展示顺序排列的[例程调用](../routine_call.md) |
| `targets` | [`action_targets`](../events/action_target_id.md) | 传给所选例程的目标，默认无目标 |

## 注意

[`invoke`](../../executor/handle_context/invoke.md) 提交时复制候选内容，可以直接引用响应函数内的局部数组。需要随机提供候选时，由定义在提交前选定候选及其顺序。空列表跳过挑选，只有一项时仍等待玩家提交。

原效果已指定目标时，可将其 `targets` 传给本次挑选。例如，选择料理效果时，各项都作用于吃料理的角色，玩家只需提交效果下标。
