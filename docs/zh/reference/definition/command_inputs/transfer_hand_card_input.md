[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **transfer_hand_card_input**

# givm::transfer_hand_card_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct transfer_hand_card_input
{
    std::span<const hand_card_id> cards;
};
```

[`transfer_hand_card`](../commands/transfer_hand_card.md) 的动态输入。按 `cards` 顺序逐张转给另一方，可以指定不同玩家的牌。序列中的手牌须有效且不重复。
