[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_writer](../settlement_writer.md) / **make_after_damage_without_defeat**

# givm::settlement_writer::make_after_damage_without_defeat

汇总同一角色受到的伤害，返回 `defeated` 为假的 [`after_damage`](../../definition/events/after_damage.md)。用于跨段共享伤害和反应信息、按段分别报告击倒的规则。

```cpp
after_damage make_after_damage_without_defeat(settlement_record hit);

template<std::ranges::forward_range Range>
    requires std::same_as<std::ranges::range_value_t<Range>, settlement_record>
after_damage make_after_damage_without_defeat(Range&& hits);
```

输入要求和其他字段的处理与 [`make_after_damage`](make_after_damage.md) 相同。每一击的 [`damage_hit::defeated`](../../definition/events/damage_hit.md) 仍然保留。可在各段用 [`with_defeated`](../../definition/events/after_damage/with_defeated.md) 生成带有该段击倒结果的通知。

## 示例

对方有一名 5 点生命的后台角色。先打 2 点，再在下一段打 3 点。下面的整理函数只适用于这个单一伤害目标的例子。它把其他记录原样转发，再将两次命中一起汇总。两段通知的总伤害相同，只有后一段报告击倒。示例使用默认广播范围，未额外加入被击倒角色的技能和附属。需要通知它们时，见[自定义整理示例](../settlement_fn.md#示例)。

```cpp
#include <algorithm>
#include <cstdint>
#include <print>
#include <ranges>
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
        return { .max_health = 5, .max_energy = 3, .health = 5, .energy = 0 };
    }
};

void resolve(givm::settlement_view input, givm::settlement_writer& output)
{
    using record = givm::settlement_record;
    auto is_hit = [](record r) { return r.holds<givm::damage_hit>(); };
    for (auto r : input.records())
        if (!is_hit(r)) output.forward(r);

    auto hits = input.records() | std::views::filter(is_hit);
    if (hits.empty()) return;
    auto total = output.make_after_damage_without_defeat(hits);
    auto same_segment = [](record a, record b) { return a.segment() == b.segment(); };
    for (auto segment : hits | std::views::chunk_by(same_segment))
    {
        bool defeated = std::ranges::any_of(segment, [](record r) {
            return r.get<givm::damage_hit>().defeated;
        });
        auto event = total.with_defeated(defeated);
        std::println("合计 {} 点，击倒 {}", event.value, event.defeated);
        output.broadcast(event);
        if (event.defeated)
            output.ensure_active_characters_alive();
    }
}

int main()
{
    character_source character;
    auto sources = givm::genshin_impact::reaction_sources_3_3_0();
    if (!sources.add(character)) return 1;
    auto hit = [](std::uint32_t value) {
        return givm::deal_damage{
            .target = { givm::relative_player::opponent, 1 },
            .value = value, .type = givm::damage_type::physical, .flags = {} };
    };
    auto result = givm::compile(
        sources, givm::genshin_impact::reaction_names_3_3_0,
        std::tuple{ givm::select_active_character_both{}, hit(2), givm::end_segment{},
                    hit(3), givm::settle{}, givm::end_game{ givm::game_result::both_loss } },
        std::tuple{}, { .mode = givm::compile_mode::normal, .settlement = resolve });
    if (!result) return 1;

    const auto& library = result->library;
    auto id = result->id_map.get_id<givm::definition_category::character>("character");
    givm::table table{ { .self_player = givm::player_id{ 0 } } };
    load_deck(table, library,
        givm::linked_deck{ .characters = { id } },
        givm::linked_deck{ .characters = { id, id } });
    givm::executor execution;
    auto random = []() -> std::uint32_t { return 0; };
    execution.start(library, table).resume(library, table, random);
    execution.view_in<givm::execution_state::initial_active_character_selection>()
        .select(library, table, random, givm::character_id{ givm::player_id{ 0 }, 0 });
    execution.view_in<givm::execution_state::remaining_active_character_selection1>()
        .select(library, table, random, givm::character_id{ givm::player_id{ 1 }, 0 });
}
```

输出

```text
合计 5 点，击倒 false
合计 5 点，击倒 true
```
