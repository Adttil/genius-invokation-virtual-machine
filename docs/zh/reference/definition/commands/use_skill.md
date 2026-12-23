[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **use_skill**

# givm::use_skill

定义于头文件 `<givm/definition.hpp>`

使出战角色立即使用一次技能，在所属结算域登记使用后通知。用于天赋牌等效果，不计算或支付技能本身的费用。

```cpp
struct use_skill_error;

struct use_skill
{
    using error_type = use_skill_error;

    using input_type = use_skill_input;

    relative_player player = relative_player::self;
    optional_skill_definition_id definition{};
    bool normal_attack = false;
};
```

## 成员类型

| | |
| --- | --- |
| `input_type` | [`use_skill_input`](../command_inputs/use_skill_input.md)，动态模式下的输入类型 |
| [`error_type`](#编译检查) | `use_skill_error` 的别名，即本命令的编译检查错误类型 |

## 输入

- 固定指定 `definition` 时，使用 `player` 当前出战角色中首个匹配该定义的技能。
- 固定指定 `normal_attack = true` 时，使用该角色首个具有 `normal_attack` 标签的技能。这两种固定模式互斥，`player` 默认选择本方，两个目标槽均为空。
- 默认构造的 `use_skill{}` 使用[动态输入](../command_inputs/use_skill_input.md)，可以直接指定技能实体，也可以按玩家选择出战角色上的指定定义或普通攻击。

执行时若没有存活的出战角色、角色受控制、指定技能不在该角色上，或技能无法响应 `this_skill_use`，则跳过本命令且不发送使用通知。隐藏技能可由本命令使用。需要目标时，由定义源提供合法目标。

## 结算

命令在执行时解析技能并确定本次使用的定义。以下三个事件中的 `definition_id` 始终指向此定义，即使技能在使用过程中[更换了定义](set_skill_definition.md)。

1. 立即广播 [`skill_will_be_used`](../events/skill_will_be_used.md)。速度初始为 `fast`，可由响应修改。
2. 未取消时执行该技能的 [`this_skill_use`](../events/this_skill_use.md) 及其结算。取消效果仍计作一次角色技能使用。
3. 将 [`skill_used`](../events/skill_used.md) 登记到当前结算域，随后继续下一条命令。通知保存最终速度，外层行动速度和行动权由外层决定。

连续调用两次 `use_skill` 时，若需要第一项技能的使用后响应在第二项技能改变下落攻击资格前完成，普通效果可先用 [`settle`](settle.md) 完成当前结算。若要让已有事件先于本次技能结算，可将技能命令放入 [`defer_effect`](defer_effect.md) 指定的普通效果中。延迟执行时才按当时的出战角色与控制状态判断能否使用。

固定和动态模式均根据技能标签、玩家在行动前保存的重击资格及使用时的下落攻击状态计算性质。技能不会自动获得充能，定义可通过 [`modify_energy`](modify_energy.md) 指定充能及其时机。

## 编译检查

```cpp
struct use_skill_error;
```

`use_skill::error_type` 是 `givm::use_skill_error` 的别名。`use_skill_error` 是本命令的结构化编译错误，`use_skill_error::reason` 是原因枚举。[`compile`](../../executor/compile.md) 根据本次定义集合与程序种类检查以下条件，并收集相应的结构化错误。

### 错误原因

| | |
| --- | --- |
| `dynamic_input_in_root` | 初始化或回合根流程使用了动态输入模式；该模式只允许用于定义源登记的效果 |
| `conflicting_skill_selection` | 同时指定了 `definition` 和 `normal_attack` |
| `invalid_player` | `player` 不是 `relative_player::self` 或 `relative_player::opponent` |
| `invalid_definition` | `definition` 的定义 ID 数值超出本次编译集合的 `skill_view` 定义数量 |

### `use_skill_error` 的成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `cause` | `reason` | 上表中的错误原因 |
| `value` | `std::uint64_t` | 出错字段的数值；定义 ID 使用其 `value()`，枚举使用其底层数值 |
| `limit` | `std::size_t` | `invalid_definition` 对应类别的定义数量，即有效 ID 数值范围的上界（不含） |

仅与当前 `cause` 对应的附加成员具有诊断含义。`dynamic_input_in_root` 不使用附加成员；动态模式不检查未使用的固定参数。

## 示例

```cpp
#include <print>

#include <givm/definition.hpp>

int main()
{
    const givm::any_command command{ givm::use_skill{} };
    const auto& skill_command = command.get<givm::use_skill>();
    std::println("默认选择本方: {}", skill_command.player == givm::relative_player::self);
    std::println("使用动态输入: {}", not skill_command.definition && not skill_command.normal_attack);
}
```

输出

```text
默认选择本方: true
使用动态输入: true
```
