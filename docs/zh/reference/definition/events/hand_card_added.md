[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **hand_card_added**

# givm::hand_card_added

定义于头文件 `<givm/definition.hpp>`

```cpp
struct hand_card_added
{
    static constexpr event_category category = event_category::normal;
    const hand_card_id card;
    const bool overflow = false;
};
```

通过非抽牌方式加入手牌后的全场通知。响应者可以通过牌的标识读取已经加入手牌的牌。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `card` | `const hand_card_id` | 本次事件对应的牌标识；只读 |
| `overflow` | `const bool` | 入手时超出手牌上限，加入后立即失效 |

## 注意

入手时先取得手牌 ID。爆牌立即使此 ID 失效，`overflow` 记录入手时是否爆牌。另有[段末是否仍在手中](../../executor/settlement_record/in_hand_at_segment_end.md)的记录。

[内置整理函数](../../executor/settlement_fn.md#内置函数)中，`official_settlement` 和 `unmerged_settlement` 通知爆牌和段末仍在接收方手中的牌。`chronological_settlement` 通知每次入手。段末之后的转移或移除不影响筛选结果。响应时请留意手牌 ID 可能已失效。

[`create_hand_card`](../commands/create_hand_card.md)、[`transfer_hand_card`](../commands/transfer_hand_card.md) 和 [`swap_hand_cards`](../commands/swap_hand_cards.md) 登记本通知。生成和转移时因超过手牌上限而爆牌的记录也会保留。

抽牌仅发送 [`card_drawn`](card_drawn.md)，不会再发送本通知。需要响应任意方式加入手牌的定义，应同时响应这两种事件；这两类入手通知互斥，响应者按该次广播的顺序结算。

## 参阅

| | |
| --- | --- |
| [`create_hand_card`](../commands/create_hand_card.md) | 向手牌中生成一张指定牌的命令 |
| [`card_drawn`](card_drawn.md) | 抽牌成功后的通知 |
