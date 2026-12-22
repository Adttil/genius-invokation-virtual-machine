[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **set_skill_definition**

# givm::set_skill_definition

定义于头文件 `<givm/definition.hpp>`

原位更换技能的定义。

```cpp
struct set_skill_definition
{
    using error_type = set_skill_definition_error;
    using input_type = set_skill_definition_input;
};
```

本命令仅使用[动态输入 `set_skill_definition_input`](../command_inputs/set_skill_definition_input.md)。

技能的实体 ID、在所属角色技能列表中的位置和 [`skill_state`](../../table/skill_state.md) 保持不变。例如，可预先在指定位置放置无效果的被动技能，在角色切换形态时把它换成可用的技能。

若技能在使用过程中更换定义，本次效果仍按原定义执行。判断本次使用了哪个技能定义时，请读取 [`skill_used::definition_id`](../events/skill_used.md)。

## 编译检查

动态输入不能用于根流程，错误为 `dynamic_input_in_root`。
