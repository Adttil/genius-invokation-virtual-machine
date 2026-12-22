[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **set_card_count_input**

# givm::set_card_count_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct set_card_count_input
{
    card_id card;
    std::uint32_t count;
};
```

[`set_card_count`](../commands/set_card_count.md) 的动态输入。用 [`card_id`](../../table/card_id.md) 指定手牌或牌堆中的牌，`count` 是新的计数值。
