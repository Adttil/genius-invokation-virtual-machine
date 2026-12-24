[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **attachment_removed**

# givm::attachment_removed

定义于头文件 `<givm/definition.hpp>`

角色附属实体或装备离场时登记的通知。主动移除和装备替换都会产生本通知。

准备技能附属可以在使用或切出时自行移除。其离场通知按实际移除命令的执行顺序登记。

三种[内置整理函数](../../executor/settlement_fn.md)都先更新历史摘要，再通知已离场的实体自身，接着通知场上的其他实体。同类实体可以用 `event.attachment == context.entity().id()` 判断是否为自身离场。安全清理前仍可按事件中的 ID 读取其定义和状态。

```cpp
struct attachment_removed
{
    static constexpr event_category category = event_category::normal;
    const attachment_id attachment;
};
```

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `attachment` | `const attachment_id` | 已移除的角色附属实体或装备标识 |

## 示例

```cpp
#include <print>

#include <givm/givm.hpp>

int main()
{
    const givm::attachment_id original{};
    givm::attachment_removed event{ .attachment = original };
    std::println("通知保留原标识: {}", event.attachment == original);
}
```

输出

```text
通知保留原标识: true
```
