[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **summon_removed**

# givm::summon_removed

定义于头文件 `<givm/definition.hpp>`

召唤物离场时登记的通知。[remove_summon](../commands/remove_summon.md) 的显式移除，以及 [modify_summon_state](../commands/modify_summon_state.md) 对带 `remove_at_zero_usages` 标签的召唤物进行耗尽移除，都会产生本通知。

三种[内置整理函数](../../executor/settlement_fn.md)都先更新历史摘要，再通知已离场的实体自身，接着通知场上的其他实体。同类实体可以用 `event.summon == context.entity().id()` 判断是否为自身离场。安全清理前仍可按事件中的 ID 读取其定义和状态。

```cpp
struct summon_removed
{
    static constexpr event_category category = event_category::normal;
    const summon_id summon;
};
```

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `summon` | `const summon_id` | 已移除的召唤物标识 |

## 示例

```cpp
#include <print>

#include <givm/givm.hpp>

int main()
{
    const givm::summon_id original{};
    givm::summon_removed event{ .summon = original };
    std::println("通知保留原标识: {}", event.summon == original);
}
```

输出

```text
通知保留原标识: true
```
