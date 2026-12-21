[givm](../../../../reference.md) / [定义](../../../definition.md) / [命令输入](../../command_inputs.md) / [heal_input](../heal_input.md) / **item**

# givm::heal_input::item

定义于头文件 `<givm/definition.hpp>`。

一次治疗的参数，作为 [`heal_input`](../heal_input.md) 数组的元素。

```cpp
struct heal_input::item
{
    effect_source_id source;
    character_target target;
    std::uint32_t value;
    healing_kind kind = healing_kind::normal;
};
```

[`character_target`](../../events/character_target.md) 可按角色 ID 或相对位置定位。两种方式都支持 `character`、`others`、`all`，不接受 `prioritized`。范围从原始锚点按角色循环顺序采样。

目标资格由 [`healing_kind`](../../events/healing_kind.md) 决定。普通治疗、生命分配及增加生命上限附带的治疗先经过 [`healing_preparation`](../../events/healing_preparation.md) 和 [`healing`](../../events/healing.md)。免于击倒和复苏跳过两轮。未取消的治疗登记 [`healed`](../../events/healed.md)，复苏成功还会在它之前登记 `character_revived`。
