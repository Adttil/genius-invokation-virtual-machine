[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **insert_deck_card_input**

# givm::insert_deck_card_input, givm::deck_card_insertion

定义于头文件 `<givm/definition.hpp>`

```cpp
struct deck_card_insertion
{
    card_definition_id definition;
    std::int32_t position = -1;
};

struct insert_deck_card_input
{
    player_id player;
    std::span<const deck_card_insertion> cards;
};
```

[`insert_deck_card{}`](../commands/insert_deck_card.md) 的动态输入。响应通过 [`invoke`](../../executor/handle_context/invoke.md) 指定玩家及插入列表。`invoke` 复制列表，允许传入局部数组。

命令按 `cards` 的顺序逐张插入。每次插入都使用当前牌堆计算位置，`0` 表示最底端，`-1` 表示最顶端，`-2` 表示顶牌之下。列表中可以混用指定位置和 [`givm::random_deck_position`](../commands/insert_deck_card.md#插入位置)。只有指定随机位置的牌才逐张消耗一次随机数。空列表不改变牌堆。

```cpp
const std::array cards{
    givm::deck_card_insertion{ first },
    givm::deck_card_insertion{ second, -2 }
};
return context.invoke(entry, givm::insert_deck_card_input{ player, cards });
```

执行后，`first` 位于牌堆顶，`second` 紧随其下。
