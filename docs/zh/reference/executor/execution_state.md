[givm](../../reference.md) / [执行](../executor.md) / **execution_state**

# givm::execution_state

定义于头文件 `<givm/runtime.hpp>`

```cpp
enum class execution_state : std::uint8_t
{
    unavailable = 0,
    finished = 0x03,
    initialized = 0x07,

    card_selection0 = 0x40,
    card_selection1 = 0x41,
    remaining_active_character_selection0 = 0x44,
    remaining_active_character_selection1 = 0x45,
    active_character_selection0 = 0x48,
    active_character_selection1 = 0x49,
    dice_reroll_selection0 = 0x4c,
    dice_reroll_selection1 = 0x4d,
    dice_selection0 = 0x50,
    dice_selection1 = 0x51,
    dice_selection_both = 0x52,
    action_selection0 = 0x54,
    action_selection1 = 0x55,
    initial_card_selection = 0x5a,
    initial_active_character_selection = 0x5e,
    selection0 = 0x60,
    selection1 = 0x61,

    health_reduced = 0x83,
    deck_cards_discarded = 0x87,
    active_character_changed = 0x8b,
    initial_active_characters_selected = 0x8f,
    round_started = 0x93,
    action_started = 0x97,
    round_end_declared = 0x9b,
    round_ending = 0x9f
};
```

执行器交回控制权时的对局现场种类，涵盖需要输入的选择、可观察的领域变化和终局。

## 枚举值

| | |
| --- | --- |
| `unavailable` | [视图诊断](execution_view_error.md)中表示当前没有可访问的现场。正常推进不会返回此值，也没有对应视图 |
| `initialized` | 已完成初始化、尚未执行游戏流程的现场 |
| `finished` | 已结束的对局 |
| `card_selection0`、`card_selection1` | 等待指定玩家换牌的现场 |
| `initial_card_selection` | 开局尚未接受任何一方换牌选择的现场 |
| `initial_active_character_selection` | 开局尚未接受任何一方出战角色选择的现场 |
| `remaining_active_character_selection0`、`remaining_active_character_selection1` | 开局已经接受一方选择、等待另一方选择出战角色的现场 |
| `active_character_selection0`、`active_character_selection1` | 等待出战角色被击倒的一方[重新选择出战](settlement_writer/ensure_active_characters_alive.md) |
| `dice_selection_both`、`dice_selection0`、`dice_selection1` | 双方投骰阶段等待重投选择的现场 |
| `action_selection0`、`action_selection1` | 等待选择行动的现场 |
| [`selection0`、`selection1`](execution_view/selection.md) | 等待指定玩家从候选中挑选一项的现场 |
| `deck_cards_discarded` | 一批牌堆牌全部被舍弃、尚未处理舍弃通知的现场 |
| `health_reduced` | 非零伤害扣除生命后的现场 |
| `active_character_changed` | 一名玩家即将设置出战角色的现场 |
| `initial_active_characters_selected` | 开局双方出战角色已经同时设置完成的现场 |
| `round_started` | 回合数已经更新、尚未检查回合上限及清空骰子的现场 |
| `action_started` | 当前玩家开始一次行动机会的现场 |
| `round_end_declared` | 当前玩家已经宣布本回合结束、尚未处理相应响应的现场 |
| `round_ending` | 即将处理回合结束的现场 |
| `dice_reroll_selection0`、`dice_reroll_selection1` | 单方重投命令等待指定玩家选择骰子的现场 |

后缀 `0`、`1` 表示当前可输入的玩家，分派此枚举后，执行视图的关联方即成为类型信息。`dice_selection_both` 表示双方仍有重投机会；一方完成后改报对应的单方状态。

枚举值显式编码：输入现场设置第 6 位，观察现场设置第 7 位，两类范围不重叠。最低两位为 `0`、`1`、`2` 时分别表示玩家 0、玩家 1、双方可输入；无输入的公开现场为 `3`。单方视图直接从最低位取得关联玩家，不维护另一份按现场分类的映射。

## 注意

以 [`compile_mode::normal`](compile_mode.md) 编译时，视图的输入提交或 [`resume`](execution_view/resume.md) 返回输入现场或 `finished`；以 `compile_mode::observed` 编译时还会返回观察现场。每种现场均可取得相应 [`execution_view`](execution_view.md)。`initial_active_characters_selected` 和四种流程通知的视图提供 `resume`，不提供其他读取或输入操作，相关信息直接从牌桌读取。

`card_selection0`、`card_selection1` 的玩家已由当前流程确定，不一定是牌桌上的行动方；`initial_card_selection` 和 `initial_active_character_selection` 允许任选先提交的一方。首次出战选择被接受后，`remaining_active_character_selection0`、`remaining_active_character_selection1` 固定等待另一方；双方选择全部被接受后才同时设置出战角色。以观察模式编译时，先报告 `initial_active_characters_selected`，随后推进才处理相应变更响应。

`active_character_changed` 时，目标角色已经确定，牌桌上仍保留原出战角色。通过相应[视图](execution_view/active_character_changed.md)取得目标后，可按其所属玩家直接读取原出战角色；下一次推进才写入目标并处理变更响应。支付已完成；资源变化通知按其所在段在结算点处理。

`round_started` 时，`round_number` 已增加；若超过上限，下一次推进才返回 `finished`。未超限时，后续推进先清空双方骰子；随后执行回合程序。该程序应先安排 `start_dice_roll_phase` 完成投骰与全部重投，再用 `start_round` 显式广播同名的 [`round_started`](../definition/events/round_started.md) 规则事件。冻结在该规则事件中解除，观察现场及投骰阶段尚未解除。

`action_started` 时，`active_player` 是当前获得行动机会的玩家：首次行动在行动阶段开始的响应结束后报告；战斗行动结束后再次报告，即使另一方已经宣布结束、仍由同一玩家行动；快速行动后继续同一次机会时不重复报告。若有 [`skip_action`](../definition/commands/skip_action.md) 标记，跳过对应玩家后只报告实际获得的新行动机会。以上行动通知均早于该次 [`before_action`](../definition/events/before_action.md) 响应。

`round_end_declared` 时，`active_player` 仍是宣布结束的一方，结束声明标记已经写入，随后推进才处理 [`round_end_declared`](../definition/events/round_end_declared.md) 响应。第一方的结束响应完成、行动机会交给另一方后，再报告 `action_started`。`round_ending` 时，`active_player` 仍是最后宣布结束的一方，结束声明标记尚未清除；随后推进才准备下一回合的先手并处理 [`round_ended`](../definition/events/round_ended.md) 响应。

`finished` 是唯一的终局标记，具体胜负由相应视图的 `result()` 给出。

## 示例

```cpp
#include <utility>
#include <cstdint>
#include <print>
#include <tuple>

#include <givm/givm.hpp>

int main()
{
    const auto basics = givm::genshin_impact::reaction_names_3_3_0;
    givm::definition_source_library sources{};
    sources.add(givm::genshin_impact::reaction_sources_3_3_0());
    auto library_result = compile(
        sources, basics,
        std::tuple{}, std::tuple{ givm::start_round{}, givm::settle{} }, { .mode = givm::compile_mode::observed });
    if(not library_result)
    {
        std::println("{}", error_string(library_result.error()));
        return 1;
    }
    const auto [library, ids] = std::move(*library_result);
    givm::table table{ { .max_rounds = 1 } };
    givm::executor execution{};
    auto random = []() -> std::uint32_t { return 0; };
    const auto initialized = execution.start(library, table);
    auto state = initialized.resume(library, table, random);
    while(state == givm::execution_state::round_started)
    {
        // 回合通知直接从牌桌取得信息。
        std::println("进入回合: {}", table.state().round_number);
        state = execution.view_in<givm::execution_state::round_started>().resume(library, table, random);
    }
    std::println("超过回合上限后结束: {}", state == givm::execution_state::finished);
}
```

输出

```text
进入回合: 1
进入回合: 2
超过回合上限后结束: true
```

## 参阅

| | |
| --- | --- |
| [`executor::view_in`](executor/view_in.md) | 取得指定种类的当前现场 |
