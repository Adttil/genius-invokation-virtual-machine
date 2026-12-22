[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **transfer_hand_card**

# givm::transfer_hand_card

定义于头文件 `<givm/definition.hpp>`

把手牌移交给另一方。

```cpp
struct transfer_hand_card
{
    using error_type = transfer_hand_card_error;

    using input_type = transfer_hand_card_input;

    relative_player player = relative_player::self;
    optional_card_definition_id definition{};
};
```

固定指定 `definition` 时，选择 `player` 一方首张匹配的有效手牌。没有匹配时跳过。省略 `definition` 时使用[动态输入 `transfer_hand_card_input`](../command_inputs/transfer_hand_card_input.md)。

牌的属性、计数和附属状态随牌转移，原 ID 失效。接收方取得新的手牌 ID，并按普通入手规则登记 [`hand_card_added`](../events/hand_card_added.md)。超过手牌上限时立即标记为爆牌。不会触发抽牌或舍弃。

## 编译检查

动态输入不能用于根流程，错误为 `dynamic_input_in_root`。固定模式检查玩家取值和定义 ID，错误分别为 `invalid_player`、`invalid_definition`。
