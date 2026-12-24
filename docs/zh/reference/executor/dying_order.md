[givm](../../reference.md) / [执行](../executor.md) / **dying_order**

# givm::dying_order

定义于头文件 `<givm/compile.hpp>`

同一段内有多名角色生命降至零时，[`compile_options::dying`](compile_options.md) 决定先为谁广播 [`character_will_be_defeated`](../definition/events/character_will_be_defeated.md)，让其有机会免于击倒。

```cpp
enum class dying_order : std::uint8_t { first_hit, lethal_hit };
```

| 值 | 广播顺序 |
| --- | --- |
| `first_hit` | 按各角色在本段第一次被命中的顺序，默认规则 |
| `lethal_hit` | 按各角色生命从正数降至零的命中顺序 |

例如，甲剩 2 点生命，乙剩 1 点。依次对甲、乙、甲各造成 1 点伤害。`first_hit` 先处理甲，`lethal_hit` 先处理乙。轮到角色时若生命已经恢复，便跳过此次濒死。若获救后再次受到致命伤，`lethal_hit` 以新一次降至零的命中为准。

[`end_segment`](../definition/commands/end_segment.md) 和 [`settle`](../definition/commands/settle.md) 结束一段时都应用此规则。[`after_damage`](../definition/events/after_damage.md) 的通知顺序另由[整理函数](settlement_fn.md)决定。
