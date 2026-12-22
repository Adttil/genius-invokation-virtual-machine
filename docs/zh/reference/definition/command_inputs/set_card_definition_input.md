[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **set_card_definition_input**

# givm::set_card_definition_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct set_card_definition_input
{
    card_id card;
    card_definition_id definition;
};
```

[`set_card_definition`](../commands/set_card_definition.md) 的动态输入。用 [`card_id`](../../table/card_id.md) 指定手牌或牌堆中的牌，用 [`card_definition_id`](../../table/card_definition_id.md) 指定新的定义。
