[givm](../../reference.md) / [执行](../executor.md) / **settlement_fn**

# givm::settlement_fn

定义于头文件 `<givm/compile.hpp>`

经过多段伤害、抽牌或切换角色后，牌桌已经发生变化，仍有一些通知和延迟效果等待处理。此函数在每个结算点把已经登记的记录排成执行顺序。整场对局通过 [`compile_options::settlement`](compile_options.md) 选用同一个函数。

```cpp
using settlement_fn = void (*)(settlement_view input, settlement_writer& output);

void official_settlement(settlement_view input, settlement_writer& output);
void unmerged_settlement(settlement_view input, settlement_writer& output);
void chronological_settlement(settlement_view input, settlement_writer& output);
```

## 内置函数

| 函数 | 每段处理顺序 | 伤害通知 |
| --- | --- | --- |
| `official_settlement`（默认） | 普通记录、保留的入手、未击倒目标、击倒目标 | 每段对每个受伤目标各一次，同组按本段首次命中顺序 |
| `unmerged_settlement` | 普通记录、保留的入手、伤害 | 按登记顺序逐击通知，击倒不后置 |
| `chronological_settlement` | 所有记录按登记顺序处理，通知每次入手 | 每次命中各通知一次 |

普通记录包括广播、单播、挑选与延迟调用等。在前两种规则中，普通记录之间和入手记录之间分别保持登记顺序。三种规则都先完成当前响应产生的独立结算，再继续下一项。即使按登记顺序处理，响应读取的仍是通知时的牌桌。

例如同一段先对甲造成伤害，接着抽牌，再治疗乙，最后又对甲造成伤害。假设没有其他通知，抽到的牌留在手中。默认依次通知治疗、抽牌、甲的合并伤害。第二种规则依次通知治疗、抽牌、甲的第一击、甲的第二击。第三种则依次通知甲的第一击、抽牌、治疗、甲的第二击。

`official_settlement` 按当前 [`settle`](../definition/commands/settle.md) 选择的范围合并对同一目标的命中。另两种内置函数忽略汇总范围。三者都使用段收尾确认的击倒结果。详见 [`after_damage`](../definition/events/after_damage.md)。

入手包括[抽牌](../definition/events/card_drawn.md)和[其他入手](../definition/events/hand_card_added.md)。前两种规则通知爆牌和[段末仍在手中](settlement_record/in_hand_at_segment_end.md)的牌。若抽到一张牌后在同段舍弃，只有 `chronological_settlement` 会发送抽牌通知。若到下一段才舍弃，即使两段共用结算点，三种规则都会发送抽牌通知。

三种规则在广播时都先选定响应者，再更新历史摘要，最后通知选中的实体。以下情况会在[全场广播](../definition/events.md#全场广播)的常规响应者之前加入额外的响应者。

- 离场或舍弃时，先通知已离场的实体自身。自身和其他响应者收到同一种事件。
- [伤害后](../definition/events/after_damage.md)通知报告击倒且目标仍未复苏时，先通知该角色的技能和附属。需要离场的附属由其定义自行移除。

若本次结算有确认击倒，三种规则都会在队尾安排一次[重新选择出战](settlement_writer/ensure_active_characters_alive.md)。

## 自定义整理

[`input`](settlement_view.md) 提供只读牌桌和待处理记录。函数通过 [`output`](settlement_writer.md) 安排工作。函数返回后才实际执行，因此整理时看不到这些响应产生的结果。需要按执行时局面决定后续效果时，可登记[延迟例程](../definition/commands/defer_routine.md)。

每个进入整理阶段的结算点调用函数一次，包括空输入。单独的 [`end_segment`](../definition/commands/end_segment.md)、等待玩家输入后的恢复和击倒后选择出战产生的切换通知都不重复整理外层记录。嵌套普通效果有自己的尾部结算，立即响应沿用外层结算域。报价时只缓存预览效果，实际执行时才有其尾部结算。

## 示例

以下规则按登记顺序逐击通知。若本击击倒的目标仍未复苏，优先通知它的技能和附属。接着按受伤方、另一方的顺序通知常规响应者。每次击倒通知完成后就安排重新选择出战。其他记录一律[转发](settlement_writer/forward.md)，包括同段移除的手牌。根流程连续结算两次，展示空输入时整理函数也会被调用。

```cpp
#include <cstdint>
#include <print>
#include <tuple>
#include <givm/givm.hpp>

void target_side_first(givm::responder_collector<givm::after_damage>& responders)
{
    const auto& event = responders.event();
    auto target = responders.table()[event.target];
    if (event.defeated && !target.state().alive)
    {
        for (auto skill : target.skills())
            responders.add(skill, givm::response_filter::valid);
        for (auto attachment : target.attachments())
            responders.add(attachment, givm::response_filter::valid);
    }
    auto player = event.target.player_id();
    responders.add_default(player);
    responders.add_default(givm::other_player(player));
}

void resolve(givm::settlement_view input, givm::settlement_writer& output)
{
    std::println("进入结算");
    for (auto record : input.records())
    {
        if (record.kind() != givm::settlement_record_kind::damage)
        {
            output.forward(record);
            continue;
        }
        auto event = output.make_after_damage(record);
        output.broadcast(event, target_side_first);
        if (event.defeated)
            output.ensure_active_characters_alive();
    }
}

int main()
{
    auto sources = givm::genshin_impact::reaction_sources_3_3_0();
    auto result = givm::compile(
        sources, givm::genshin_impact::reaction_names_3_3_0,
        std::tuple{ givm::settle{}, givm::settle{}, givm::end_game{ givm::game_result::both_loss } },
        std::tuple{}, { .mode = givm::compile_mode::normal, .settlement = resolve }
    );
    if (!result) return 1;

    givm::table table;
    givm::executor execution;
    auto random = []() -> std::uint32_t { return 0; };
    execution.start(result->library, table).resume(result->library, table, random);
}
```

输出

```text
进入结算
进入结算
```
