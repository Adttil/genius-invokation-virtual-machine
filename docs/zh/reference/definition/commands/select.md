[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **select**

# givm::select

定义于头文件 `<givm/definition.hpp>`

```cpp
struct select
{
    using error_type = select_error;
    using input_type = select_input;
};
```

登记一次挑选。玩家从有序的[例程调用](../routine_call.md)中选择一项。具体结果由所选例程决定，例如将牌加入手牌、创建召唤物或对原目标施加效果。

## 成员类型

| | |
| --- | --- |
| `input_type` | [`select_input`](../command_inputs/select_input.md)，指定玩家、来源、候选列表和共用目标 |
| `error_type` | [`select_error`](#编译检查)，本命令的编译检查错误 |

## 结算

1. 命令在当前段的事件队列中依次登记挑选请求和 [`selected`](../events/selected.md) 通知，继续执行后续命令。候选为空时跳过两项登记。
2. [结算](settle.md)到该请求时，执行器返回 `selection0` 或 `selection1`，等待指定玩家输入。只有一项也需要提交选择。
3. 调用方通过[挑选视图](../../executor/execution_view/selection.md)查看候选并提交从 0 开始的下标。执行器向所选例程发送 [`this_routine_call`](../events/this_routine_call.md)。多个候选可以使用同一例程并携带不同参数。
4. 所选例程及其派生效果全部结算后，执行器广播 `selected`。处理完该通知才继续外层队列中的下一项。

若调用方已经确定要执行的例程，无需玩家挑选，可使用 [`defer_routine`](defer_routine.md)。

## 编译检查

本命令只接受动态输入。初始化或回合根流程使用本命令时，编译报告 `select_error`，其 `cause` 为 `select_error::reason::dynamic_input_in_root`。

## 示例

玩家在一个万能元素骰与两个火元素骰之间挑选。两个候选共用产骰例程，由 `counter` 指明奖励。示例提交第二项。

```cpp
#include <array>
#include <cstdint>
#include <print>
#include <string_view>
#include <tuple>
#include <utility>

#include <givm/givm.hpp>

struct dice_routine
{
    static constexpr auto category = givm::definition_category::routine;
    std::string_view name() const { return "产骰"; }

    auto compile(givm::definition_compile_context& context) const
    {
        return context.add_normal_effect(givm::add_dice{});
    }

    static givm::normal_effect handle(
        const givm::normal_effect& entry, givm::this_routine_call& event,
        givm::handle_context<givm::player_view>& context, std::uint32_t = 0)
    {
        givm::dice_counts dice{};
        if(event.call.counter == 1) dice[givm::elemental_dice::omni] = 1;
        else dice[givm::elemental_dice::pyro] = 2;
        return context.invoke(entry, givm::add_dice_input{ context.entity().id(), dice });
    }
};

struct choice_card
{
    static constexpr auto category = givm::definition_category::card;
    std::string_view name() const { return "挑选骰子"; }
    auto routine_dependencies() const { return std::array{ "产骰" }; }

    struct data
    {
        givm::normal_effect entry;
        givm::routine_definition_id routine;
    };

    data compile(givm::definition_compile_context& context) const
    {
        return { context.add_normal_effect(givm::select{}),
            *context.resolve_id<givm::definition_category::routine>("产骰") };
    }

    static givm::normal_effect handle(
        const data& d, givm::round_started&,
        givm::handle_context<givm::deck_card_view>& context, std::uint32_t = 0)
    {
        const std::array options{
            givm::routine_call{ .routine = d.routine, .counter = 1 },
            givm::routine_call{ .routine = d.routine, .counter = 2 }
        };
        const auto card = context.entity();
        return context.invoke(d.entry, givm::select_input{ card.player().id(), card.id(), options });
    }
};

int main()
{
    const dice_routine routine{};
    const choice_card card{};
    givm::definition_source_library sources{};
    if(not sources.add(givm::genshin_impact::reaction_sources_3_3_0())) return 1;
    if(not sources.add(routine, card)) return 1;
    auto result = compile(sources, givm::genshin_impact::reaction_names_3_3_0,
        std::tuple{}, std::tuple{ givm::start_round{}, givm::settle{},
            givm::end_game{ givm::game_result::both_loss } }, { .mode = givm::compile_mode::normal });
    if(not result) return 1;
    const auto [library, ids] = std::move(*result);
    givm::table table{};
    load_deck(table, library,
        givm::linked_deck{ .cards = { ids.get_id<givm::definition_category::card>(card.name()) } }, {});
    givm::executor execution{};
    auto random = []() -> std::uint32_t { return 0; };
    const auto state = execution.start(library, table).resume(library, table, random);
    if(state != givm::execution_state::selection0) return 1;
    const auto view = execution.view_in<givm::execution_state::selection0, givm::role::player0>();
    std::println("候选数为 {}", view.options().size());
    if(not view.selection_validate(1)) return 1;
    view.select(library, table, random, 1);
    std::println("火元素骰有 {} 个", table[givm::player_id{ 0 }].state().dice[givm::elemental_dice::pyro]);
}
```

输出

```text
候选数为 2
火元素骰有 2 个
```
