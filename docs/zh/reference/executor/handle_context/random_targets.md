[givm](../../../reference.md) / [执行](../../executor.md) / [handle_context](../handle_context.md) / **random_targets**

# givm::handle_context::random_targets

定义于头文件 `<givm/definition_source.hpp>`

```cpp
[[nodiscard]] bool random_targets(hand_card_view card, action_targets& result) const
    requires (Category != event_category::preview);

[[nodiscard]] bool random_targets(skill_view skill, action_targets& result) const
    requires (Category != event_category::preview);

[[nodiscard]] bool random_targets(attachment_view technique, action_targets& result) const
    requires (Category != event_category::preview);
```

从手牌、技能或特技当前允许的完整目标组合中随机选一组。例如，要求自动打出一张牌并随机指定目标时，定义可以先调用本函数，再把选出的目标交给 [`play_card`](../../definition/commands/play_card.md)。

## 参数

| | |
| --- | --- |
| `card` | 按 [`card_target_validation`](../../definition/queries/card_target_validation.md) 确定目标的手牌 |
| `skill` | 按 [`skill_target_validation`](../../definition/queries/skill_target_validation.md) 确定目标的技能 |
| `technique` | 按 [`technique_target_validation`](../../definition/queries/technique_target_validation.md) 确定目标的特技装备 |
| `result` | 用来接收选中组合的 [`action_targets`](../../definition/events/action_target_id.md) |

## 返回值

有完整组合时返回 `true` 并写入 `result`。合法的零目标也是一种完整组合，选中时写入 `action_targets{}`。没有完整组合时返回 `false`，保留 `result` 的原值。

## 目标顺序与随机数

先查询零目标。若[查询结果](../../definition/queries/target_validation.md)允许继续，则按 `table.players()` 的顺序遍历双方。每方依次按 `characters()`、`supports()`、`summons()` 的顺序尝试下一目标。每个第一目标允许继续时，先尝试它的所有第二目标，再处理下一个第一目标。

`valid_complete` 与 `valid_complete_or_continue` 都计入完整组合。后者先计入当前组合，再尝试增加目标。第一个完整组合直接保留，从第二个起每遇到第 `n` 个完整组合就取一次 [`random()`](random.md)。若 `(std::uint64_t(random()) * n >> 32) == 0`，就用该组合替换当前结果。只有一个或没有完整组合时不取随机数。

## 注意

组合合法性完全由目标查询决定。函数不另外检查发动条件或费用，也不执行行动。普通和立即响应可以使用本函数，预览响应不能使用。

## 示例

抽到这张牌时，尝试随机指定目标并自动打出。它采用默认的目标规则，唯一合法组合是零目标，仍然能成功打出。

```cpp
#include <cstdint>
#include <print>
#include <string_view>
#include <tuple>
#include <utility>
#include <givm/givm.hpp>

struct auto_card
{
    static constexpr auto category = givm::definition_category::card;
    std::string_view name() const { return "自动打牌"; }

    givm::normal_effect compile(givm::definition_compile_context& context) const
    {
        return context.add_normal_effect(givm::play_card{});
    }

    static givm::normal_effect handle(
        const givm::normal_effect& entry, givm::card_drawn& event,
        givm::handle_context<givm::hand_card_view>& context, std::uint32_t)
    {
        const auto card = context.entity();
        if(event.overflow || card.id() != event.card) return {};
        givm::action_targets targets{};
        if(not context.random_targets(card, targets)) return {};
        return context.invoke(entry, givm::play_card_input{ card.id(), targets });
    }

    static givm::normal_effect handle(
        const givm::normal_effect&, givm::this_card_play& event,
        givm::handle_context<givm::hand_card_view>&, std::uint32_t)
    {
        std::println("打出时的目标数为 {}", givm::action_target_count(event.targets));
        return {};
    }
};

int main()
{
    const auto_card card{};
    givm::definition_source_library sources{};
    if(not sources.add(givm::genshin_impact::reaction_sources_3_3_0())) return 1;
    if(not sources.add(card)) return 1;
    auto result = compile(sources, givm::genshin_impact::reaction_names_3_3_0,
        std::tuple{}, std::tuple{ givm::draw_cards{ .position = 0 }, givm::settle{},
            givm::end_game{ givm::game_result::both_loss } }, { .mode = givm::compile_mode::normal });
    if(not result) return 1;
    const auto [library, ids] = std::move(*result);
    givm::table table{ { .self_player = givm::player_id{ 0 } } };
    load_deck(table, library,
        givm::linked_deck{ .cards = { ids.get_id<givm::definition_category::card>(card.name()) } }, {});
    givm::executor execution{};
    auto random = []() -> std::uint32_t { return 0; };
    execution.start(library, table).resume(library, table, random);
}
```

输出

```text
打出时的目标数为 0
```
