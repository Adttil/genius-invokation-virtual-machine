[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **character_will_be_defeated**

# givm::character_will_be_defeated

定义于头文件 `<givm/definition.hpp>`

```cpp
struct character_will_be_defeated;
```

本段中，伤害使角色的生命从正数降至零时，角色进入待处理的濒死名单。段收尾时，若该角色仍存活且生命为零，就立即广播本事件。多名角色等待处理时，[`dying_order`](../../executor/dying_order.md) 决定按本段首次命中顺序还是致命命中顺序广播。角色自身的技能和尚未清除的附属也能响应。

响应可使用 [`heal`](../commands/heal.md) 的 `healing_kind::prevent_defeat` 恢复生命。广播及全部响应效果完成后，生命非零的目标免于此次击倒。生命仍为零的目标被确认击倒，清空充能和元素附着。

本段濒死处理全部完成后统一[判断终局](../../executor/simultaneous_defeat_rule.md)。若对局继续，内置规则在结算点处理该目标本段的 [`after_damage`](after_damage.md) 前清理附属，并逐个发送 [`this_character_defeated`](this_character_defeated.md)。击倒只计入确认击倒的这一段。

广播期间可以执行其他程序和等待输入，复制执行器及牌桌后也可独立恢复。观察模式先报告扣血现场，恢复执行后才进入本广播。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `target` | `const character_id` | 生命已降至零的角色；只读 |

## 示例

```cpp
#include <print>
#include <variant>

#include <givm/givm.hpp>

int main()
{
    givm::character_will_be_defeated event{ .target = { givm::player_id{ 1 }, 0 } };
    std::println("濒死角色索引: {}", event.target.index());
}
```

输出

```text
濒死角色索引: 0
```
