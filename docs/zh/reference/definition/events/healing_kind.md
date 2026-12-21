[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **healing_kind**

# givm::healing_kind

定义于头文件 `<givm/definition.hpp>`。

指定治疗种类，决定目标资格和治疗流程。可用于 [`heal`](../commands/heal.md) 固定参数、[`heal_input`](../command_inputs/heal_input.md) 和治疗事件。

```cpp
enum class healing_kind : std::uint8_t
{
    normal,
    prevent_defeat,
    revive,
    distribution,
    increase_max_health
};
```

| 值 | 目标资格及行为 |
| --- | --- |
| `normal` | 存活且生命非零，经过取消和修正两轮广播 |
| `prevent_defeat` | 存活且生命为零，跳过两轮广播，不产生复苏通知 |
| `revive` | 已击倒，跳过两轮广播。实际恢复非零生命时将 `alive` 置为 `true`，并在 `healed` 前记录 `character_revived` |
| `distribution` | 生命分配产生的治疗，资格和流程同 `normal` |
| `increase_max_health` | 增加生命上限所附带的治疗，资格和流程同 `normal` |

治疗种类由命令指定。[`increase_max_health`](../commands/increase_max_health.md) 先增加上限，再按需发起同名种类的治疗。仅在 `heal` 中指定这一种类不会改变生命上限。
