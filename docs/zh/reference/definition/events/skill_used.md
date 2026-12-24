[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **skill_used**

# givm::skill_used

定义于头文件 `<givm/definition.hpp>`

```cpp
struct skill_used;
```

技能使用完成后的通知。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `skill` | `const skill_id` | 本次使用的技能标识；只读 |
| `definition_id` | [`const skill_definition_id`](../../table/skill_definition_id.md) | 本次使用时确定的技能定义 ID |
| `targets` | `const action_targets` | 本次采用的两个目标位置；只读，未使用的位置忽略 |
| `speed` | [`const action_speed`](../../enums/action_speed.md) | `skill_will_be_used` 最终确定的速度；独立 `use_skill` 命令不据此改变外层行动速度；只读 |
| `effect_cancelled` | `const bool` | 本次技能效果是否已被取消；只读 |

## 注意

技能、定义 ID 与目标沿用[使用前通知](skill_will_be_used.md)的值。即使技能已[更换定义](../commands/set_skill_definition.md)，`event.definition_id` 仍指向本次使用的定义。`context.table()[event.skill].definition_id()` 则返回此刻的定义。

即使原效果被取消，也会登记本事件，`effect_cancelled` 保留取消结果。

[`use_skill`](../commands/use_skill.md) 在技能自身效果结束时将本事件登记到调用者的结算域。后续命令可继续运行，直到显式结算点或普通效果自动结算。天赋牌中的使用后通知会在 [`card_played`](card_played.md) 之前完成。

响应者通过 [`context.library().used_skill_flags(event, context.table())`](../../executor/definition_library/used_skill_flags.md) 读取此刻有效的技能性质。较早的响应若切换出战角色或移除附属，后续响应可能得到不同结果。技能收尾单独登记。内置规则在全部响应完成后执行收尾，仅清除仍处于 `consumed` 的下落攻击状态。

## 示例

```cpp
#include <print>
#include <variant>

#include <givm/givm.hpp>

int main()
{
    givm::skill_used event{ .skill = {}, .definition_id = {}, .targets = {}, .speed = givm::action_speed::combat, .effect_cancelled = false };
    std::println("效果已取消: {}", event.effect_cancelled);
}
```

输出

```text
效果已取消: false
```
