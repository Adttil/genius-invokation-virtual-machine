[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **play_card**

# givm::play_card

定义于头文件 `<givm/definition.hpp>`

从手牌自动打出一张牌，跳过费用和玩家选择。

```cpp
struct play_card
{
    using error_type = play_card_error;

    using input_type = play_card_input;

    relative_player player = relative_player::self;
    optional_card_definition_id definition{};
};
```

固定指定 `definition` 时，选择 `player` 一方首张匹配的有效手牌。没有匹配时跳过。省略 `definition` 时使用[动态输入 `play_card_input`](../command_inputs/play_card_input.md)。

执行时检查手牌是否仍在原位、是否定义了 [`this_card_play`](../events/this_card_play.md) 响应，并通过 [`card_target_validation`](../queries/card_target_validation.md) 逐步验证目标。条件不满足时跳过，不移除手牌，也不通知打出。

固定输入或动态输入省略目标时，从空目标开始，依次尝试每个允许的下一目标，最多两层。每层按玩家 0、玩家 1 的顺序，在各方按角色、支援、召唤物的顺序遍历。仅对合法完整组合抽样。第一个组合直接保留，第 `n` 个组合在 `(std::uint64_t(random()) * n >> 32) == 0` 时替换当前结果。只有一个合法组合时不取随机数。

牌离手后立即广播 [`card_will_be_played`](../events/card_will_be_played.md)。行动速度和效果取消标记取自牌本身。未取消时执行这张牌的 [`this_card_play`](../events/this_card_play.md) 响应及其结算。两种情况都会在外层登记 [`card_played`](../events/card_played.md)，不改变外层行动速度或行动权。

若要等前面登记的事件结算后再尝试打牌，把本命令写入 [`defer_program`](defer_program.md) 指定的普通效果。

## 编译检查

动态输入不能用于根流程，错误为 `dynamic_input_in_root`。固定模式检查玩家取值和定义 ID，错误分别为 `invalid_player`、`invalid_definition`。
