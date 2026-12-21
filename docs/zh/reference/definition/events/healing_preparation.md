[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **healing_preparation**

# givm::healing_preparation

定义于头文件 `<givm/definition.hpp>`

```cpp
struct healing_preparation;
```

治疗量修正前的立即事件。普通治疗、生命分配和增加生命上限所附带的治疗逐目标广播本事件。免于击倒和复苏跳过此轮及下一轮。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `source` | `const effect_source_id` | 本次治疗的来源 |
| `target` | `const character_id` | 本次治疗的目标 |
| `expected_value` | `const std::uint32_t` | 修正前的预期治疗量，尚未受缺失生命值限制 |
| `kind` | `const healing_kind` | [治疗种类](healing_kind.md) |
| `cancelled` | `bool` | 初值为 `false`，响应者可置为 `true` 取消本次治疗 |

本轮的后续响应者仍可读取 `cancelled`。仅在治疗尚未取消时生效的响应，应先检查此标记。广播结束时若已取消，跳过该目标的 [`healing`](healing.md)、恢复和 [`healed`](healed.md) 通知。取消附带治疗不会撤销已经增加的生命上限。未取消时，即使目标满血也会继续修正和通知。
