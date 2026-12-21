[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **healing**

# givm::healing

定义于头文件 `<givm/definition.hpp>`

```cpp
struct healing;
```

[`healing_preparation`](healing_preparation.md) 结束且治疗未被取消后，立即广播本事件。响应者可以调整预期治疗量。满血或请求值为 `0` 时仍广播。全部响应完成后，命令根据目标当时缺失的生命值限制实际恢复量。

范围治疗逐目标完成两轮立即广播和恢复，在结算点按记录顺序广播 [`healed`](healed.md)。免于击倒和复苏跳过两轮立即广播。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `source` | `const effect_source_id` | 本次治疗的来源；只读 |
| `target` | `const character_id` | 将接受治疗的角色；只读 |
| `value` | `std::uint32_t` | 预期治疗量，可由响应者调整 |
| `kind` | `const healing_kind` | [治疗种类](healing_kind.md) |

## 示例

```cpp
#include <print>
#include <variant>

#include <givm/givm.hpp>

int main()
{
    givm::healing event{ .source = givm::support_id{}, .target = {}, .value = 2 };
    ++event.value;
    std::println("治疗量: {}", event.value);
}
```

输出

```text
治疗量: 3
```
