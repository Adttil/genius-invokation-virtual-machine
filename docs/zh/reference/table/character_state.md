[givm](../../reference.md) / [牌桌](../table.md) / **character_state**

# givm::character_state

定义于头文件 `<givm/table.hpp>`

```cpp
struct character_state;
```

角色在队伍中的位置，以及对局中的生命值、充能、自身元素、元素附着和可装备的武器类别。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `max_health` | `std::uint32_t` | 生命值上限 |
| `max_energy` | `std::uint32_t` | 充能上限 |
| `health` | `std::uint32_t` | 当前生命值 |
| `energy` | `std::uint32_t` | 当前充能 |
| `element` | [`element`](../enums/element.md) | 角色自身的元素，默认 `element::none` |
| `aura` | [`element_aura`](../enums/element_aura.md) | 当前元素附着，默认 none |
| `allowed_weapon_types` | [`weapon_type_mask`](../enums/weapon_type_mask.md) | 允许装备的武器类别，默认全部为 false，表示不能装备武器 |
| `alive` | `bool` | 默认 true；仍存活或濒死，确认击倒后为 false |
| `energy_tag` | [`optional_tag_id`](optional_tag_id.md) | 充能类型；默认空值表示普通充能，非空值表示对应标签的替代充能 |
| `position` | `std::uint32_t` | 角色在所属玩家队伍中的当前位置，从零开始，随换位或插队更新 |

## 注意

`alive && health != 0` 表示正常存活，`alive && health == 0` 表示濒死，`!alive` 表示已经确认击倒。濒死的免于击倒恢复和击倒后的复苏由不同治疗种类表达。

`element` 表示角色自身的元素，`aura` 表示角色当前受到的元素附着，两者互相独立。角色元素通过 [`character_initial_state`](../definition/queries/character_initial_state.md) 初始化，可用 [`set_character_element`](../definition/commands/set_character_element.md) 修改。角色定义上的元素标签独立于此字段。元素调和以当前出战角色的 `element` 作为默认转换结果。

普通充能和替代充能共用 `energy` 与 `max_energy`，分别表示当前点数与上限。角色在同一时刻只持有 `energy_tag` 指定的一种充能。

效果程序可以用 [`set_energy`](../definition/commands/set_energy.md) 赋值，或用 [`modify_energy`](../definition/commands/modify_energy.md) 按增量修改充能；两者都将结果限制在零和当前 `max_energy` 之间，不改变 `energy_tag`，结果变化时将充能变化通知加入当前段。使用技能本身不会自动获得充能，增益应由技能效果程序显式执行。

通过 [`operator[]`](../enums/weapon_type_mask/operator_at.md) 读取指定武器类别是否允许装备，通过 [`set`](../enums/weapon_type_mask/set.md) 和 [`reset`](../enums/weapon_type_mask/reset.md) 修改。例如，`state.allowed_weapon_types.set(weapon_type::sword)` 允许单手剑，`state.allowed_weapon_types.reset(weapon_type::sword)` 禁止单手剑。可以同时允许多个类别；`weapon_type::none` 不表示一种可装备的武器，不能传给这些接口。

这个状态记录当前装备限制。角色定义的武器类别标签仍可用于描述角色和判断其他效果；两者不自动同步。

要装备的武器类型由其 attachment 定义的 `sword`、`claymore`、`polearm`、`bow` 或 `catalyst` 标签决定，这些类型标签互斥。目标验证可以据此检查对应类别是否允许；添加命令不自动执行这项检查。

## 示例

```cpp
#include <print>

#include <givm/givm.hpp>

int main()
{
    givm::character_state value{ .max_health = 10, .max_energy = 3, .health = 8, .energy = 1 };
    std::println("生命值: {}/{}", value.health, value.max_health);
    std::println("充能: {}/{}", value.energy, value.max_energy);
}
```

输出

```text
生命值: 8/10
充能: 1/3
```
