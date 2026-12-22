[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **return_hand_card_input**

# givm::return_hand_card_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct return_hand_card_input
{
    std::span<const hand_card_id> cards;
    std::optional<std::int32_t> position = -1;
};
```

[`return_hand_card`](../commands/return_hand_card.md) 的动态输入。按 `cards` 顺序逐张放回，各张牌分别按其所属玩家当时的牌堆大小确定位置。序列中的手牌须有效且不重复。

`position` 默认为 `-1`，表示牌堆顶。`0` 表示牌堆底。非负值是从底部算起的偏移，负值 `-p-1` 是从顶部算起的偏移 `p`。偏移不得超过当前牌堆大小。`std::nullopt` 表示每张牌独立取一次随机数，插入下标为 `std::uint64_t(random()) * (size + 1) >> 32`。
