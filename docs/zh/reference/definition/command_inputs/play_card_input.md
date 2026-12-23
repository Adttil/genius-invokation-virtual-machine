[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **play_card_input**

# givm::play_card_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct play_card_input
{
    hand_card_id card;
    action_targets targets{};
};
```

[`play_card`](../commands/play_card.md) 的动态输入。用 `card` 指定手牌实体，用 [`targets`](../events/action_target_id.md) 指定本次打出的目标。省略时按无目标打出。命令不校验目标组合，也不随机选取目标。需要随机选取时见 [`handle_context::random_targets`](../../executor/handle_context/random_targets.md)。
