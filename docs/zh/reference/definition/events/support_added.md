[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **support_added**

# givm::support_added

定义于头文件 `<givm/definition.hpp>`

```cpp
struct support_added
{
    static constexpr event_category category = event_category::normal;
    const support_id support;
};
```

支援加入场上后的全场通知。[`add_support`](../commands/add_support.md) 每成功创建一个支援，就在事件队列中登记一次本事件。启用 [`this_support_enter`](this_support_enter.md) 时，自身入场效果产生的记录先于本通知登记。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `support` | [`const support_id`](../../table/support_id.md) | 新支援的实体 ID |

## 注意

响应时可通过 `context.table()[event.support]` 读取该支援。要求支援仍在场的效果应检查其有效性。

支援区已满导致添加失败、[`transfer_support`](../commands/transfer_support.md) 转移已有支援和 [`set_support_definition`](../commands/set_support_definition.md) 更换定义都不会登记本事件。
