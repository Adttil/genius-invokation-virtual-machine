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
| `official_settlement`（默认） | 普通记录、保留的入手、未击倒目标、击倒目标 | 每段对每个受伤目标各一次，同组按本段首次受伤顺序 |
| `unmerged_settlement` | 普通记录、保留的入手、伤害 | 按登记顺序逐击通知，击倒不后置 |
| `chronological_settlement` | 普通记录、保留的入手和伤害按原登记顺序处理 | 每次命中各通知一次 |

普通记录包括广播、单播、离场、挑选与延迟调用等。在前两种规则中，普通记录之间和入手记录之间分别保持登记顺序。三种规则都先完成当前响应产生的独立结算，再继续下一项。按登记顺序处理也只改变后续工作的顺序，响应读取的仍是通知时的牌桌。

例如同一段先对甲造成伤害，接着抽牌，再治疗乙，最后又对甲造成伤害。默认依次通知治疗、抽牌、甲的合并伤害。第二种规则依次通知治疗、抽牌、甲的第一击、甲的第二击。第三种则依次通知甲的第一击、抽牌、治疗、甲的第二击。

`official_settlement` 按当前 [`settle`](../definition/commands/settle.md) 选择的范围合并对同一目标的命中。另两种内置函数忽略汇总范围。三者都使用段收尾确认的入手保留结果和击倒结果。详见 [`after_damage`](../definition/events/after_damage.md)。

## 自定义整理

[`input`](settlement_view.md) 提供只读牌桌和待处理记录。函数通过 [`output`](settlement_writer.md) 安排工作。函数返回后才实际执行，因此整理时看不到这些响应产生的结果。需要按执行时局面决定后续效果时，可登记[延迟例程](../definition/commands/defer_routine.md)。

每个进入整理阶段的结算点调用函数一次，包括空输入。单独的 [`end_segment`](../definition/commands/end_segment.md)、等待玩家输入后的恢复和击倒后选择出战产生的切换通知都不重复整理外层记录。嵌套普通效果有自己的尾部结算，立即响应沿用外层结算域。报价时只缓存预览效果，实际执行时才有其尾部结算。

## 示例

以下规则按登记顺序逐击通知，并且让清理附属时新产生的实体也能响应这次伤害。若希望保持清理前的候选名单，可在击倒分支改用 [`broadcast_with_defeat_cleanup`](settlement_writer/broadcast_with_defeat_cleanup.md)，省去单独的清理和广播。示例的根流程故意连续结算两次，以展示空输入时的行为。

```cpp
#include <cstdint>
#include <print>
#include <tuple>
#include <givm/givm.hpp>

void resolve(givm::settlement_view input, givm::settlement_writer& output)
{
    using kind = givm::settlement_record_kind;
    bool check_active = false;
    std::println("进入结算");
    for (auto record : input.records())
    {
        if (record.kind() == kind::damage)
        {
            auto summary = output.summarize_damage(record);
            bool defeated = record.get<givm::damage_hit>().defeated;
            if (defeated)
            {
                output.clear_defeated_attachments(summary);
                check_active = true;
            }
            output.broadcast(summary, defeated);
        }
        else if (record.kind() != kind::hand_entry || record.retained())
            output.forward(record);
    }
    if (check_active) output.check_active_characters();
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
