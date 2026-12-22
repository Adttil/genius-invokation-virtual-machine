[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **trigger_end_phase_input**

# givm::trigger_end_phase_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct trigger_end_phase_input
{
    std::span<const summon_id> summons;
};
```

[`trigger_end_phase`](../commands/trigger_end_phase.md) 的动态输入。给出召唤物 ID 序列。每一项登记一次，可以重复指定同一召唤物。
