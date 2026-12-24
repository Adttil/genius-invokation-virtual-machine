[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **combat_status_removed**

# givm::combat_status_removed

定义于头文件 `<givm/definition.hpp>`

出战状态离场时登记的通知。

三种[内置整理函数](../../executor/settlement_fn.md)都先更新历史摘要，再通知已离场的实体自身，接着通知场上的其他实体。同类实体可以用 `event.status == context.entity().id()` 判断是否为自身离场。安全清理前仍可按事件中的 ID 读取其定义和状态。

```cpp
struct combat_status_removed
{
    static constexpr event_category category = event_category::normal;
    const combat_status_id status;
};
```

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `status` | `const combat_status_id` | 已移除的出战状态标识 |

## 示例

```cpp
#include <print>

#include <givm/givm.hpp>

int main()
{
    const givm::combat_status_id original{};
    givm::combat_status_removed event{ .status = original };
    std::println("通知保留原标识: {}", event.status == original);
}
```

输出

```text
通知保留原标识: true
```
