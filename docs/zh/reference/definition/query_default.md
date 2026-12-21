[givm](../../reference.md) / [定义](../definition.md) / **query_default**

# givm::query_default

定义于头文件 `<givm/definition.hpp>`

```cpp
constexpr character_state query_default(const character_initial_state&) noexcept;
constexpr support_state query_default(const support_state_limit&) noexcept;
constexpr summon_state query_default(const summon_state_limit&) noexcept;
constexpr combat_status_state query_default(const combat_status_state_limit&) noexcept;
constexpr attachment_state query_default(const attachment_state_limit&) noexcept;
constexpr optional_definition_id<givm::definition_category::skill> query_default(const character_initial_skill&) noexcept;
constexpr action_cost_requirement query_default(const skill_initial_cost&) noexcept;
constexpr target_validation query_default(const skill_target_validation& query) noexcept;
constexpr action_cost_requirement query_default(const technique_initial_cost&) noexcept;
constexpr target_validation query_default(const technique_target_validation& query) noexcept;
constexpr card_state query_default(const card_initial_state&) noexcept;
constexpr void query_default(const card_state_modification&) noexcept;
constexpr target_validation query_default(const card_target_validation& query) noexcept;
constexpr bool query_default(const card_equipment_target_validation&) noexcept;
```

静态定义源没有提供某项查询，或[动态定义源](source_protocol.md#动态定义源)的 `can_query<Q>()` 返回 `false` 时，给出该查询的默认结果。定义源协议通过未限定名称的 `query_default(parameters)` 调用，以参数相关查找（ADL）选择匹配方法。

## 返回值

| 查询 | 默认结果 |
| --- | --- |
| [`character_initial_state`](queries/character_initial_state.md) | `character_state{}`。 |
| [`support_state_limit`](queries/support_state_limit.md) | `support_state`，两个字段均为 `UINT32_MAX`。 |
| [`summon_state_limit`](queries/summon_state_limit.md) | `summon_state`，两个字段均为 `UINT32_MAX`。 |
| [`combat_status_state_limit`](queries/combat_status_state_limit.md) | `combat_status_state`，两个字段均为 `UINT32_MAX`。 |
| [`attachment_state_limit`](queries/attachment_state_limit.md) | `attachment_state`，两个字段均为 `UINT32_MAX`。 |
| [`character_initial_skill`](queries/character_initial_skill.md) | 无效 ID，表示没有初始技能。 |
| [`skill_initial_cost`](queries/skill_initial_cost.md) | 零骰子、零充能费用，行动速度为 `action_speed::combat`。 |
| [`skill_target_validation`](queries/skill_target_validation.md) | `target_count() == 0` 时为 `valid_complete`，否则为 `invalid`。 |
| [`technique_initial_cost`](queries/technique_initial_cost.md) | 零骰子、零充能费用，行动速度为 `action_speed::combat`。 |
| [`technique_target_validation`](queries/technique_target_validation.md) | `target_count() == 0` 时为 `valid_complete`，否则为 `invalid`。 |
| [`card_initial_state`](queries/card_initial_state.md) | `card_state{}`：零骰子、零充能费用，行动速度为 `action_speed::fast`，允许元素调和。 |
| [`card_state_modification`](queries/card_state_modification.md) | 不修改传入状态。 |
| [`card_target_validation`](queries/card_target_validation.md) | `target_count() == 0` 时为 `valid_complete`，否则为 `invalid`。 |
| [`card_equipment_target_validation`](queries/card_equipment_target_validation.md) | `false`。 |

## 注意

默认方法与源查询的返回类型都须正好等于查询类型的 `result_t`。空查询的默认结果也在编译定义库时保存；非空查询使用本次传入的参数。

## 示例

```cpp
#include <print>

#include <givm/givm.hpp>

int main()
{
    const auto state = givm::query_default(givm::character_initial_state{});
    const auto card = givm::query_default(givm::card_initial_state{});
    std::println("默认初始生命: {}", state.health);
    std::println("默认快速行动: {}", card.cost.speed == givm::action_speed::fast);
}
```

输出

```text
默认初始生命: 0
默认快速行动: true
```
