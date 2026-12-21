[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **healed**

# givm::healed

定义于头文件 `<givm/definition.hpp>`

```cpp
struct healed;
```

角色治疗完成后的通知。命令记录修正后的预期治疗量和受生命上限限制的实际恢复量。各种治疗均在结算点按当前段的记录顺序通知。满血时仍通知，实际恢复量为 `0`。已取消的治疗跳过通知。

例如目标生命为 `9/10`，原定治疗量为 `3`，经 [`healing`](healing.md) 修正为 `2`。本次通知的 `expected_value` 为 `2`，`value` 为 `1`。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `source` | `const effect_source_id` | 本次治疗的来源；只读 |
| `target` | `const character_id` | 已接受治疗的角色；只读 |
| `value` | `const std::uint32_t` | 本次实际恢复的生命值；只读 |
| `kind` | `const healing_kind` | [治疗种类](healing_kind.md) |
| `expected_value` | `const std::uint32_t` | 修正后、按缺失生命值截断前的预期治疗量 |

## 示例

```cpp
#include <print>
#include <variant>

#include <givm/givm.hpp>

int main()
{
    givm::healed event{ .source = givm::support_id{}, .target = {}, .value = 2 };
    std::println("治疗量: {}", event.value);
}
```

输出

```text
治疗量: 2
```
