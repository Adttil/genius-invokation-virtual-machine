[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **remove_hand_card**

# givm::remove_hand_card

定义于头文件 `<givm/definition.hpp>`

直接移除手牌，不触发舍弃。

```cpp
struct remove_hand_card
{
    using error_type = remove_hand_card_error;

    using input_type = remove_hand_card_input;

    relative_player player = relative_player::self;
    optional_card_definition_id definition{};
};
```

固定指定 `definition` 时，选择 `player` 一方首张匹配的有效手牌。没有匹配时跳过。省略 `definition` 时使用[动态输入 `remove_hand_card_input`](../command_inputs/remove_hand_card_input.md)。

指定的手牌和附属状态失效，跳过舍弃时的自身效果及全场通知。需要舍弃时使用 [`discard_hand_card`](discard_hand_card.md)。

## 编译检查

动态输入不能用于根流程，错误为 `dynamic_input_in_root`。固定模式检查玩家取值和定义 ID，错误分别为 `invalid_player`、`invalid_definition`。
