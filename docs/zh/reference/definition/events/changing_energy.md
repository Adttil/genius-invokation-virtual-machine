[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **changing_energy**

# givm::changing_energy

定义于头文件 `<givm/definition.hpp>`

```cpp
struct changing_energy;
```

[`modify_energy`](../commands/modify_energy.md) 为每个有效的存活目标分别广播的立即事件。响应者可以修改增量。每个目标的初始增量均来自命令输入，包括零增量。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `target` | `const character_id` | 充能将要改变的角色；只读 |
| `delta` | `std::int64_t` | 本次变化量，正数增加，负数减少 |

## 注意

广播结束后，命令将修正后的增量应用到角色此时的充能，再按上下限截断。结果发生变化时记录 [`energy_changed`](energy_changed.md)。[`set_energy`](../commands/set_energy.md) 和支付充能跳过增量调整。

## 示例

```cpp
#include <print>
#include <variant>

#include <givm/givm.hpp>

int main()
{
    givm::changing_energy event{ .target = {}, .delta = 1 };
    ++event.delta;
    std::println("调整后的增加量: {}", event.delta);
}
```

输出

```text
调整后的增加量: 2
```
