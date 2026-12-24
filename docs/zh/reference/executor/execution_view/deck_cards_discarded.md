[givm](../../../reference.md) / [执行](../../executor.md) / [execution_view](../execution_view.md) / **execution_view<deck_cards_discarded>**

# givm::execution_view<execution_state::deck_cards_discarded>

定义于头文件 `<givm/runtime.hpp>`

```cpp
template<role Role>
class execution_view<execution_state::deck_cards_discarded, Role>;
```

一批牌堆顶的卡牌已经全部舍弃、尚未处理舍弃通知时的观察视图。仅在 `compile_mode::observed` 下报告；实际舍弃零张牌时不报告。

视图不需要输入。下一次推进继续执行，结算点按所选规则处理每张牌的[舍弃通知](../../definition/events/deck_card_discarded.md)。

## 成员函数

| | |
| --- | --- |
| [`resume`](resume.md) | 继续至下一处输入、观察或终局现场。 |
| [`cards`](deck_cards_discarded/cards.md) | 取得本批被舍弃的牌，按从牌堆顶向下的顺序排列。 |
