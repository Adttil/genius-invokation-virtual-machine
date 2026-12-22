[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **this_skill_use**

# givm::this_skill_use

定义于头文件 `<givm/definition.hpp>`

```cpp
struct this_skill_use;
```

执行所选技能自身效果时，提供这项技能及其目标。技能定义通过响应中的 `invoke` 提交效果入口。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `skill` | `const skill_id` | 本次使用的技能；只读。 |
| `definition_id` | [`const skill_definition_id`](../../table/skill_definition_id.md) | 本次使用时确定的技能定义 ID |
| `targets` | `const action_targets` | 本次采用的两个目标位置；只读，未使用的位置忽略。 |
| `flags` | `const skill_flags` | 使用前广播结束后、技能本体开始时取得的性质 |

## 注意

行动候选包含出战角色中支持本事件且不带 `hidden_skill` 标签的有效技能。隐藏技能仍可通过 [`use_skill`](../commands/use_skill.md) 调用。

本事件由 `definition_id` 指定的技能定义响应。即使技能已经[更换定义](../commands/set_skill_definition.md)，本次效果仍由原定义执行。

行动选择先完成支付，然后广播 [`skill_will_be_used`](skill_will_be_used.md)；[`use_skill`](../commands/use_skill.md) 命令直接从该广播开始，不支付技能费用。广播及其响应完成后，只有未被取消的技能效果才执行本事件。其效果完成后再广播 [`skill_used`](skill_used.md)。

技能分类通过定义标签表达，不影响本事件是否存在。

[`using_skill_flags`](../../executor/definition_library/using_skill_flags.md) 在技能本体开始时取得普通攻击的重击和下落攻击性质。定义可通过 `event.flags.to_damage_flags()` 显式传递给动态伤害输入。
