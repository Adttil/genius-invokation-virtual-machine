[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **trigger_end_phase**

# givm::trigger_end_phase

定义于头文件 `<givm/definition.hpp>`

让指定召唤物响应一次结束阶段事件。

```cpp
struct trigger_end_phase
{
    using error_type = trigger_end_phase_error;

    using input_type = trigger_end_phase_input;

    relative_player player = relative_player::self;
    optional_summon_definition_id definition{};
};
```

固定指定 `definition` 时，选择 `player` 一方的该定义召唤物。该召唤物须存在。省略 `definition` 时使用[动态输入 `trigger_end_phase_input`](../command_inputs/trigger_end_phase_input.md)。

在当前结算域按指定顺序登记 [`round_ended`](../events/round_ended.md) 单播。只通知选中的召唤物，跳过在轮到它时已离场的目标。不会推进回合、广播给其他实体或清除下落攻击资格。需要等效果处理完毕才继续时，在普通效果中使用 [`settle`](settle.md)。

## 编译检查

动态输入不能用于根流程，错误为 `dynamic_input_in_root`。固定模式检查玩家取值和定义 ID，错误分别为 `invalid_player`、`invalid_definition`。
