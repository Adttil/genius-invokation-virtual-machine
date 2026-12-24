[givm](../../reference.md) / [执行](../executor.md) / **defeat_rule**

# givm::defeat_rule

定义于头文件 `<givm/compile.hpp>`

段收尾时，若有玩家失去最后一名存活角色，由 [`compile_options::defeat`](compile_options.md) 决定是否结束对局及本局的[胜负](../enums/game_result.md)。

```cpp
enum class defeat_rule : std::uint8_t { both_loss, first_defeated_loses, none };
```

| 值 | 段末处理 |
| --- | --- |
| `both_loss` | 无存活角色的一方告负，双方均无存活角色时双方都告负。默认规则 |
| `first_defeated_loses` | 按逐击顺序，先失去最后一名存活角色的一方告负 |
| `none` | 仅确认击倒，允许对局继续到结算点，由规则自行安排终局 |

前两种规则都等本段全部[濒死广播](dying_order.md)完成后再判断终局。比较逐击顺序时，只看经段收尾确认的击倒。即使濒死广播的先后不同，采用的仍是命中顺序。

例如，甲乙双方各剩一名角色。先命中甲但未致命，接着击倒乙，最后击倒甲。若双方都未获救，`first_defeated_loses` 判甲获胜，即使按 `first_hit` 先为甲广播濒死。

选择 `none` 时，自定义[整理函数](settlement_fn.md)可以在选定的位置安排 [`end_game`](settlement_writer/end_game.md)。超过[回合上限](../definition/commands/start_round.md)时，双方仍均告负。
