[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **deal_damage**

# givm::deal_damage

定义于头文件 `<givm/definition.hpp>`

造成伤害并执行相应元素反应。固定参数描述一次单体或范围伤害，动态参数允许按顺序提交多次伤害；[`end_segment`](end_segment.md) 决定哪些伤害归于同一段，[`settle`](settle.md) 决定何时处理通知。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `source` | `relative_character_target` | 固定来源，只允许单个角色 |
| `target` | `relative_character_target` | 固定目标及范围；默认偏移为 `INT32_MAX`，表示动态模式 |
| `value` | `std::uint32_t` | 基础伤害 |
| `multiplier_numerator` | `std::uint16_t` | 初始倍率分子，默认 1 |
| `multiplier_denominator` | `std::uint16_t` | 初始倍率分母，默认 1，不能为零 |
| `type` | `damage_type` | 伤害类型 |
| `flags` | `damage_flags` | 伤害属性 |

默认构造消费一个 [`deal_damage_input`](../command_inputs/deal_damage_input.md)，按数组顺序执行。固定模式把上述标量值复制到程序，不使用数组输入。每次单体或范围操作开始时采样目标，`others` 排除原始定位角色；范围内已确认击倒者被排除，中途复活或新增角色不进入这次范围。

普通目标不自动转移。同段生命为零但仍 `alive` 的角色仍完成伤害计算和反应；确认击倒后跳过。只有明确指定 `character_selection::prioritized`，才从指定位置开始按循环顺序选择第一名 `alive && health > 0` 的角色，不改变出战位置，也不请求选出战。

## 计算和反应

每个目标依次处理 `damage_preparation`、`damage_calculation`、所选反应定义的加伤、倍率、`damage_effect`，然后扣除生命。加值和倍率修饰使用同一次 `damage_calculation`；全部加值完成后只计算一次倍率，向上取整并饱和至 `UINT32_MAX`。倍率分子和分母可直接修改；叠加倍率时各效果向分子增加相应增量，向分母乘入相应因子。

在 `damage_preparation` 结束后、`damage_calculation` 开始前，根据元素组合确定反应槽位。一旦确定反应，就在当前段登记 [`after_elemental_reaction`](../events/after_elemental_reaction.md)。[`reaction_ownership`](../../executor/reaction_ownership.md) 决定使用哪一方的反应映射，默认取目标的对方。`cancel_reaction_bonus` 取消所选反应的加伤响应。反应将发生时，`elemental_reaction_will_occur` 的 `new_aura` 已预填，可直接修改；`cancel_default_effects` 取消反应定义的后续效果。两个取消标记独立，反应事实仍进入通知。

扣血后立即执行本次元素附着及反应定义的后续程序，其产生的通知归于当前段。超导、感电与扩散的默认派生伤害带有 `reaction_damage` 标志。若引发反应的命中带有 `skill_damage`，派生伤害来源为[所属角色](../events/damage_source_id.md#技能伤害归属)，其余情况保留原始来源。反应事件始终保留引发反应的具体来源。随库提供的草原核、激化领域、燃烧烈焰和结晶护盾在所选反应表的一方生成。后续命令读取已经更新的牌桌。

## 段收尾和通知

扣血不会立即广播濒死。段收尾时，对本段仍待处理且生命为零的存活角色依[所选顺序](../../executor/dying_order.md)广播 [`character_will_be_defeated`](../events/character_will_be_defeated.md)。免于击倒效果使用 `healing_kind::prevent_defeat` 恢复生命。响应结束后仍为零才确认击倒、清空充能和附着。整段濒死处理完成后统一判断终局。若双方全员都被击倒，应用[同段胜负规则](../../executor/simultaneous_defeat_rule.md)。

每次命中登记一条 [`damage_hit`](../events/damage_hit.md)。结算点由[整理函数](../../executor/settlement_fn.md)根据这些记录安排 [`after_damage`](../events/after_damage.md) 通知。默认按段向每个受伤目标通知一次，同一目标在本次结算的多个段之间共享汇总。使用 `settle{ .damage = damage_summary_scope::segment }` 可让各段独立汇总。逐击通知时，每次通知只包含一击。

默认规则每段先处理普通记录，再处理保留的入手记录，最后处理伤害通知。先通知本段未击倒的目标，再通知本段已击倒的目标，同组按本段首次命中顺序处理。对已击倒目标，先确定伤害响应者及顺序，再逐个清理角色附属并依次完成 [`this_character_defeated`](../events/this_character_defeated.md)、自身离场和普通离场通知，最后按预定顺序处理伤害响应。

## 观察

观察模式在每次实际扣血之后返回 [`health_reduced`](../../executor/execution_view/health_reduced.md)，提供本击来源、伤害类型、反应和最终值。伤害值不以原有生命为上限。此时尚未处理本段的濒死与伤害后通知。

## 编译检查

`error_type` 为 `deal_damage_error`。检查动态根程序、来源和目标的玩家及范围、伤害类型、零倍率分母；错误的 `cause` 给出原因，`value` 给出相关字段值。

## 示例

```cpp
#include <utility>
#include <array>
#include <cstdint>
#include <print>
#include <string_view>
#include <tuple>

#include <givm/givm.hpp>

struct character_source
{
    static constexpr auto category = givm::definition_category::character;
    struct definition_type {};
    std::string_view name() const { return "character"; }
    definition_type compile(givm::definition_compile_context&) const { return {}; }

    static givm::character_state query(const definition_type&, const givm::character_initial_state&)
    {
        return { .max_health = 10, .max_energy = 3, .health = 10, .energy = 0 };
    }
};

int main()
{
    character_source source{};
    const auto basics = givm::genshin_impact::reaction_names_3_3_0;
    givm::definition_source_library sources{};
    sources.add(givm::genshin_impact::reaction_sources_3_3_0());
    if(not sources.add(source)) return 1;
    const std::array damages{
        givm::deal_damage{
            .source = givm::relative_character_target{ givm::relative_player::self, 0 },
            .target = givm::relative_character_target{ givm::relative_player::opponent, 0 },
            .value = 3, .type = givm::damage_type::physical, .flags = {} },
        givm::deal_damage{
            .source = givm::relative_character_target{ givm::relative_player::self, 0 },
            .target = givm::relative_character_target{ givm::relative_player::opponent, 0, givm::character_selection::others },
            .value = 1, .type = givm::damage_type::piercing, .flags = {} }
    };
    auto library_result = compile(
        sources, basics,
        std::tuple{ givm::select_active_character_both{}, damages[0], damages[1] },
        std::tuple{}, { .mode = givm::compile_mode::normal });
    if(not library_result)
    {
        std::println("{}", error_string(library_result.error()));
        return 1;
    }
    const auto [library, ids] = std::move(*library_result);
    givm::table table{ { .max_rounds = 0, .self_player = givm::player_id{ 0 } } };
    const auto definition = ids.get_id<givm::definition_category::character>("character");
    load_deck(table, library,
        givm::linked_deck{ .characters = { definition } },
        givm::linked_deck{ .characters = { definition, definition } });
    const givm::character_id target{ givm::player_id{ 1 }, 0 };
    const givm::character_id other{ givm::player_id{ 1 }, 1 };
    auto random = []() -> std::uint32_t { return 0; };
    givm::executor execution{};
    const auto initialized = execution.start(library, table);
    initialized.resume(library, table, random);
    execution.view_in<givm::execution_state::initial_active_character_selection>().select(library, table, random, givm::character_id{ givm::player_id{ 0 }, 0 });
    execution.view_in<givm::execution_state::remaining_active_character_selection1>().select(library, table, random, givm::character_id{ givm::player_id{ 1 }, 0 });
    std::println("目标剩余生命: {}", table[target].state().health);
    std::println("其余角色剩余生命: {}", table[other].state().health);
}
```

输出

```text
目标剩余生命: 7
其余角色剩余生命: 9
```

## 参阅

| | |
| --- | --- |
| [`damage_preparation`](../events/damage_preparation.md) | 伤害属性修饰事件 |
| [`damage_calculation`](../events/damage_calculation.md) | 伤害计算事件 |
| [`damage_effect`](../events/damage_effect.md) | 扣除生命前的伤害结算事件 |
| [`after_damage`](../events/after_damage.md) | 伤害及其元素附着结算完成后的通知 |
