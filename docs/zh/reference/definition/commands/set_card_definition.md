[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **set_card_definition**

# givm::set_card_definition

定义于头文件 `<givm/definition.hpp>`

原位更换手牌或牌堆中一张牌的定义。

```cpp
struct set_card_definition
{
    using error_type = set_card_definition_error;
    using input_type = set_card_definition_input;
};
```

本命令仅使用[动态输入 `set_card_definition_input`](../command_inputs/set_card_definition_input.md)。

牌的实体 ID、位置、自身计数和附着状态保持不变。从新定义的 [`card_initial_state`](../queries/card_initial_state.md) 取得初始状态，再按原顺序应用各附着状态的 [`card_state_modification`](../queries/card_state_modification.md)，最后恢复原有的 [`card_state::count`](../../table/card_state.md)。

更换定义不会触发抽牌、入手或添加卡牌附着状态的通知。

## 编译检查

动态输入不能用于根流程，错误为 `dynamic_input_in_root`。
