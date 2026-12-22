[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **return_hand_card**

# givm::return_hand_card

定义于头文件 `<givm/definition.hpp>`

将手牌放回所属玩家的牌堆。

```cpp
struct return_hand_card
{
    using error_type = return_hand_card_error;

    using input_type = return_hand_card_input;

    relative_player player = relative_player::self;
    optional_card_definition_id definition{};
    std::optional<std::int32_t> position = -1;
};
```

固定指定 `definition` 时，选择 `player` 一方首张匹配的有效手牌。没有匹配时跳过。省略 `definition` 时使用[动态输入 `return_hand_card_input`](../command_inputs/return_hand_card_input.md)。

保留牌的属性、计数和附属状态。原手牌 ID 失效，牌堆中产生新 ID。不会触发舍弃或入手事件。

`position` 默认为 `-1`，表示牌堆顶。`0` 表示牌堆底。非负值是从底部算起的偏移，负值 `-p-1` 是从顶部算起的偏移 `p`。偏移不得超过当前牌堆大小。`std::nullopt` 表示每张牌独立取一次随机数，插入下标为 `std::uint64_t(random()) * (size + 1) >> 32`。

## 编译检查

动态输入不能用于根流程，错误为 `dynamic_input_in_root`。固定模式检查玩家取值和定义 ID，错误分别为 `invalid_player`、`invalid_definition`。
