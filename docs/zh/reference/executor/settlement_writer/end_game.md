[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_writer](../settlement_writer.md) / **end_game**

# givm::settlement_writer::end_game

安排在本次结算的指定位置结束对局。此前的通知及派生响应照常执行。执行到这里时，对局以给定的[结果](../../enums/game_result.md)结束，后续工作不再执行。

```cpp
void end_game(game_result result);
```

`result` 应为某一方获胜或双方告负。Debug 构建中传入 `game_result::no_result` 或其他无效值会抛出 `std::invalid_argument`。

调用时就要指定结果，[整理函数](../settlement_fn.md)只能看到本次整理开始时的牌桌。若前面的工作已经结束对局，先产生的结果生效。

要由整理函数决定最后一名角色被击倒后的胜负，可在编译时选用 [`defeat_rule::none`](../defeat_rule.md)。否则，段收尾可能在进入整理函数之前就结束对局。

## 示例

下例约定首个被击倒角色的所属方告负。编译时选择 `defeat_rule::none`，以便全员被击倒的情况也由这条规则处理。若本次没有击倒，就按 [`official_settlement`](../settlement_fn.md#内置函数) 结算。若有击倒，则按命中顺序确定首个被击倒的角色，直接安排终局，跳过本次通知。

```cpp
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
        return { .max_health = 5, .max_energy = 3, .health = 5, .energy = 0 };
    }
};

void first_defeat_ends_game(givm::settlement_view input, givm::settlement_writer& output)
{
    for (auto record : input.records())
    {
        if (!record.holds<givm::damage_hit>()) continue;
        auto hit = record.get<givm::damage_hit>();
        if (!hit.defeated) continue;
        output.end_game(hit.target.player_id() == givm::player_id{ 0 }
            ? givm::game_result::player_1_win : givm::game_result::player_0_win);
        return;
    }
    givm::official_settlement(input, output);
}

int main()
{
    character_source character;
    auto sources = givm::genshin_impact::reaction_sources_3_3_0();
    if (!sources.add(character)) return 1;
    givm::deal_damage hit{
        .target = { givm::relative_player::opponent, 1 },
        .value = 5, .type = givm::damage_type::physical, .flags = {} };
    auto result = givm::compile(
        sources, givm::genshin_impact::reaction_names_3_3_0,
        std::tuple{ givm::select_active_character_both{}, hit, givm::settle{},
                    givm::end_game{ givm::game_result::both_loss } },
        std::tuple{}, { .mode = givm::compile_mode::normal, .settlement = first_defeat_ends_game,
                        .defeat = givm::defeat_rule::none });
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
    std::println("玩家 0 获胜 {}",
        execution.view_in<givm::execution_state::finished>().result()
            == givm::game_result::player_0_win);
}
```

输出

```text
玩家 0 获胜 true
```
