[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **return_hand_card_input**

# givm::return_hand_card_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct return_hand_card_input
{
    std::span<const hand_card_id> cards;
    std::int32_t position = -1;
};
```

[`return_hand_card`](../commands/return_hand_card.md) 的动态输入。按 `cards` 顺序逐张放回，各张牌分别按其所属玩家当时的牌堆大小确定位置。序列中的手牌须有效且不重复。

`position` 使用 [`insert_deck_card` 的插入位置规则](../commands/insert_deck_card.md#插入位置)。默认值 `-1` 表示牌堆顶，`0` 表示牌堆底。指定 `givm::random_deck_position` 时，每张牌分别取一次随机数。空列表不消耗随机数。
