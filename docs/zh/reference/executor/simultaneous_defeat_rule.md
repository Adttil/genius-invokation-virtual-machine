[givm](../../reference.md) / [执行](../executor.md) / **simultaneous_defeat_rule**

# givm::simultaneous_defeat_rule

定义于头文件 `<givm/compile.hpp>`

段收尾时，双方都没有存活角色的情况下，由 [`compile_options::simultaneous_defeat`](compile_options.md) 决定本局的[胜负](../enums/game_result.md)。

```cpp
enum class simultaneous_defeat_rule : std::uint8_t { both_loss, first_defeated_loses };
```

| 值 | 结果 |
| --- | --- |
| `both_loss` | 双方均告负，默认规则 |
| `first_defeated_loses` | 按逐击顺序，先失去最后一名存活角色的一方告负 |

两种规则都等本段全部[濒死广播](dying_order.md)完成后再判断终局。比较逐击顺序时，只看经段收尾确认的击倒。即使濒死广播的先后不同，采用的仍是命中顺序。

例如，甲乙双方各剩一名角色。先命中甲但未致命，接着击倒乙，最后击倒甲。若双方都未获救，`first_defeated_loses` 判甲获胜，即使按 `first_hit` 先为甲广播濒死。

超过[回合上限](../definition/commands/start_round.md)时，双方仍均告负。
