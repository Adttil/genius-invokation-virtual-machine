[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **remove_hand_card_input**

# givm::remove_hand_card_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct remove_hand_card_input
{
    std::span<const hand_card_id> cards;
};
```

[`remove_hand_card`](../commands/remove_hand_card.md) 的动态输入。按 `cards` 的顺序移除指定的手牌。序列中的手牌须有效且不重复。
