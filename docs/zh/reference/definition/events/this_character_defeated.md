[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **this_character_defeated**

# givm::this_character_defeated

所属角色被击倒，结算点清理其附属时，逐个向本次清理的附属发送此事件。只有 [attachment_view](../../table/attachment_view.md) 可以订阅。

```cpp
struct this_character_defeated
{
    static constexpr event_category category = event_category::normal;
    const after_damage damage;
};
```

`damage` 是这次确认击倒关联的 [`after_damage`](after_damage.md)，`defeated` 为真。内置规则稍后广播同一伤害结果。`damage.reaction.any()` 判断汇总范围内是否发生过反应。默认跨段汇总时，反应可能来自其他段。要检查具体命中，请读取 `damage.hits`。

响应时附属已经离场，仍可通过 `context.entity()` 读取其定义和状态。本次响应与独立结算完成后，依次处理 [this_attachment_remove](this_attachment_remove.md) 和 [attachment_removed](attachment_removed.md)。普通移除、免于击倒以及终局跳过清理时均不发送此事件。

需要阻止击倒时，应订阅段收尾期间的 [character_will_be_defeated](character_will_be_defeated.md)。
