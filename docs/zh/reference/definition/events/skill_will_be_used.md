[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **skill_will_be_used**

# givm::skill_will_be_used

定义于头文件 `<givm/definition.hpp>`

```cpp
struct skill_will_be_used;
```

技能效果生效前的事件。响应者可以调整行动速度或取消技能效果。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `skill` | `const skill_id` | 本次使用的技能标识；只读 |
| `targets` | `const action_targets` | 本次采用的两个目标位置；只读，未使用的位置忽略 |
| `speed` | [`action_speed`](../../enums/action_speed.md) | 行动选择时为本次行动速度；独立 `use_skill` 命令初始为 `fast`，不改变外层行动速度 |
| `effect_cancelled` | `bool` | 是否取消技能效果，初始为 false |
| `flags` | `const skill_flags` | 本次生效前广播开始时取得的技能性质 |

## 注意

行动选择在费用结算完成后广播本事件；[`use_skill`](../commands/use_skill.md) 命令直接广播，不计算或支付技能费用。响应者可以将 `effect_cancelled` 设为 `true`，跳过技能自身的 [`this_skill_use`](this_skill_use.md)；这不会退还费用或取消之后的 [`skill_used`](skill_used.md) 广播。

独立命令保留响应修改后的 `speed` 并传给完成通知。外层行动速度和行动权保持不变，角色技能使用按[下落攻击规则](../../enums/plunging_status.md)推进资格。

## 示例

```cpp
#include <print>
#include <variant>

#include <givm/givm.hpp>

int main()
{
    givm::skill_will_be_used event{ .skill = {}, .targets = {}, .speed = givm::action_speed::combat, .effect_cancelled = false };
    event.effect_cancelled = true;
    std::println("效果已取消: {}", event.effect_cancelled);
}
```

输出

```text
效果已取消: true
```

技能本体开始时重新读取 [`using_skill_flags`](../../executor/definition_library/using_skill_flags.md)。若本次广播改变了出战角色或相关附属，技能本体读到的性质也会随之变化。
