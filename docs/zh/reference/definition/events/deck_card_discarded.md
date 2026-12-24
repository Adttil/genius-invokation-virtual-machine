[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **deck_card_discarded**

# givm::deck_card_discarded

定义于头文件 `<givm/definition.hpp>`

```cpp
struct deck_card_discarded
{
    static constexpr event_category category = event_category::normal;
    const deck_card_id card;
};
```

[舍弃命令](../commands/discard_deck_cards.md)为每张被舍弃的牌登记一次本事件。三种[内置整理函数](../../executor/settlement_fn.md)都先更新历史摘要，再通知被舍弃的牌自身，接着通知场上的其他实体。

同类卡牌可以用 `event.card == context.entity().id()` 判断是否为自身被舍弃。此时整批牌及其附着状态都已离场，安全清理前仍可按 ID 读取定义和状态。

只有明确的舍弃命令产生本事件。打出牌、元素调和和手牌溢出均不产生舍弃通知。
