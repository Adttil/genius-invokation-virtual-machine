[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **cost_of_skill**

# givm::cost_of_skill

定义于头文件 `<givm/definition.hpp>`

```cpp
struct cost_of_skill;
```

使用技能的费用计算事件。响应者可以调整所需骰子、充能与行动速度。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `skill` | `const skill_id` | 本次准备使用的技能；只读。 |
| `targets` | `const action_targets` | 已选定的目标；`null` 为空槽。 |
| `requirement` | [`action_cost_requirement`](../../table/action_cost_requirement.md) | 技能使用的骰子、充能费用与行动速度。 |
| `flags` | `const skill_flags` | 报价时的技能性质。支付不改变已保存的重击资格，后续切换和附属变化会影响后续技能判定 |

## 注意

报价绑定来源及完整目标，预览响应仅调用一次，不接收响应编号。同一报价的全部响应读取不变的牌桌，依次修改费用事件，并通过 `invoke(...)` 缓存确认后才执行的效果及其输入。不同目标可以产生不同费用或不同的资源消耗效果。

响应不得使用随机数。执行缓存的预览效果后不重新报价，并忽略其返回编号。同一窗口的同一操作和目标组合只报价一次，Debug 检查误用，Release 由调用方保证。
