[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **play_card_input**

# givm::play_card_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct play_card_input
{
    hand_card_id card;
    std::optional<action_targets> targets{};
};
```

[`play_card`](../commands/play_card.md) 的动态输入。用 `card` 指定手牌实体。省略 `targets` 表示自动选取合法组合，显式传入 `action_targets{}` 表示仅尝试无目标打出。指定的组合无效时跳过，不随机改选。
