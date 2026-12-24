[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **damage_hit**

# givm::damage_hit

定义于头文件 `<givm/definition.hpp>`

记录一次命中的结果。伤害依次经过属性修饰、数值计算、抵挡和扣血后登记。段收尾再确认其中哪一击造成击倒。通过 [`after_damage::hits`](after_damage.md) 读取这些记录。

| 成员 | 类型 | 说明 |
| --- | --- | --- |
| `source` | [`damage_source_id`](damage_source_id.md) | 本击来源 |
| `target` | `character_id` | 本击实际目标 |
| `value` | `std::uint32_t` | 抵挡后的伤害值，可为零，也可超过命中前生命值 |
| `type` | `damage_type` | 本击伤害类型 |
| `flags` | `damage_flags` | 本击的伤害属性 |
| `reaction` | `optional_reaction_id` | 本击引发的[反应](../../table/reaction_id.md)，无反应时为空 |
| `defeated` | `bool` | 本击是否导致了经段收尾确认的击倒 |

例如目标受到致命伤害后，同段又被命中一次。后一次命中发生时，目标生命已为零。如果段收尾确认了先前的击倒，只有第一次命中的 `defeated` 为真。若第一次获救，之后再次被击倒，则以最终未获救的那次降至零生命的命中为准。
