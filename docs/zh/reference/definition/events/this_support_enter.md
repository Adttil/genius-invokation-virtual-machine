[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **this_support_enter**

# givm::this_support_enter

定义于头文件 `<givm/definition.hpp>`

```cpp
struct this_support_enter
{
    static constexpr event_category category = event_category::immediate;
};
```

新支援的自身入场效果。[`add_support`](../commands/add_support.md) 成功创建支援后，默认立即向它发送本事件。响应通过 `context.entity()` 取得新支援及其初始状态。

响应使用 [`immediate_effect`](../effect.md)，产生的记录归入调用方当前段。自身响应结束后，命令才登记 [`support_added`](support_added.md)，然后继续下一条命令。

将 `add_support::trigger_self_enter` 设为 `false` 可略过自身入场效果，成功添加时仍登记 `support_added`。
