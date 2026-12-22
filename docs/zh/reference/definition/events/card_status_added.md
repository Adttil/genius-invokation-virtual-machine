[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **card_status_added**

# givm::card_status_added

定义于头文件 `<givm/definition.hpp>`

给一张牌附加状态后的普通通知。[`add_card_status`](../commands/add_card_status.md) 首次附加或重复叠加时各登记一次。修改层数、移除状态和带着状态移动卡牌都不产生此事件。

```cpp
struct card_status_added
{
    static constexpr event_category category = event_category::normal;
    const card_id card;
    const card_status_definition_id definition_id;
};
```

[`card`](../../table/card_id.md) 是附加时的牌 ID，`definition_id` 是附加的状态定义。通知处理前牌可能已经移动或被打出。需要继续操作时应先确认该牌及相应状态依然有效。
