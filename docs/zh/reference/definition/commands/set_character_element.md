[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **set_character_element**

# givm::set_character_element

定义于头文件 `<givm/definition.hpp>`

设置一名角色自身的元素。

```cpp
struct set_character_element
{
    using error_type = set_character_element_error;
    using input_type = set_character_element_input;

    relative_character_target character{ {}, std::numeric_limits<std::int32_t>::max() };
    element value = element::none;
};
```

固定模式通过 [`character`](../events/relative_character_target.md) 指定相对位置。执行时若找不到目标角色，跳过本命令。`character.offset` 为默认值 `std::numeric_limits<std::int32_t>::max()` 时，命令从 [`set_character_element_input`](../command_inputs/set_character_element_input.md) 读取角色 ID 和元素。

只写入 [`character_state::element`](../../table/character_state.md)，允许设为 [`element::none`](../../enums/element.md)。角色的定义、标签和元素附着保持不变。要给角色附着元素或引发反应，请使用 [`apply_element`](apply_element.md)。

## 编译检查

`set_character_element_error::cause` 指明原因，枚举参数无效时 `value` 记录其底层数值。

| 原因 | 条件 |
| --- | --- |
| `dynamic_input_in_root` | 在初始化或回合根流程中使用动态输入 |
| `invalid_character_player` | 固定模式下的 `character.player` 超出 `self`、`opponent` 的范围 |
| `invalid_character_selection` | 固定模式下的 `character.selection` 不是 `character_selection::character` |
| `invalid_element` | 固定模式下的 `value` 不是已声明的元素值 |
