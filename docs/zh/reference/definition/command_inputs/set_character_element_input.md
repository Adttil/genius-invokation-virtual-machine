[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **set_character_element_input**

# givm::set_character_element_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct set_character_element_input
{
    character_id character;
    element value;
};
```

[`set_character_element`](../commands/set_character_element.md) 的动态输入。用 [`character_id`](../../table/character_id.md) 指定角色，[`value`](../../enums/element.md) 是新的角色元素，允许为 `element::none`。
