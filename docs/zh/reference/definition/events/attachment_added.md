[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **attachment_added**

# givm::attachment_added

定义于头文件 `<givm/definition.hpp>`

角色获得新附属实体或装备时登记的通知。可以用 `context.table()[event.attachment]` 取得该实体，再通过 `context.library().is_preparing_skill(attachment.definition_id())` 判断定义是否带有准备技能标签。

```cpp
struct attachment_added
{
    static constexpr event_category category = event_category::normal;
    const attachment_id attachment;
};
```

[`add_attachment`](../commands/add_attachment.md) 和 [`attach`](../commands/attach.md) 实际创建实体时各登记一次。重复施加给已有实体、被免疫和转移已有附件都不会登记本事件。替换装备时，先登记旧装备离场，再登记新装备加入。

通知按登记顺序结算。即使结算到该通知时实体已经失效，仍能通过原 ID 读取定义。要求实体仍在场的效果需要额外判断 `attachment.is_valid()`。
