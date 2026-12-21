[givm](../../../reference.md) / [定义](../../definition.md) / [查询](../queries.md) / **technique_target_validation**

# givm::technique_target_validation

定义于头文件 `<givm/definition.hpp>`

```cpp
struct technique_target_validation;
```

请特技自己的定义分步检查目标与其他特技使用条件，并告知调用方能否完成或继续选择。

## 成员类型

| | |
| --- | --- |
| `result_t` | [`target_validation`](target_validation.md) |

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `technique` | [`attachment_view`](../../table/attachment_view.md) | 准备使用的特技。 |
| `table` | `const givm::table&` | 当前行动发生的牌桌。 |
| `library` | `const definition_library&` | 与牌桌配套的定义库，用于查询目标等实体的定义标签和其他定义信息。 |
| `targets` | `action_targets` | 两个目标位置；未提供的位置为 `null` 空类别。 |

## 成员函数

`constexpr std::size_t target_count() const noexcept` 根据 [`targets`](../events/action_target_id.md) 中首个空槽的位置返回已选目标数。

## 注意

查询以只读参数对象传给定义源，直接返回检查结果，不修改事件、不返回后续效果入口，也不接收随机源。没有相应源查询时使用 [`query_default`](../query_default.md)：零目标返回 `valid_complete`，非零目标返回 `invalid`。

`target_count() == 0` 可以表达必须选择目标、允许不选但也可继续选择，或者无需目标且不能继续选择，分别返回 `valid_incomplete`、`valid_complete_or_continue`、`valid_complete`。特技使用条件不满足时仍可返回 `invalid`。

只需一个目标的特技在第一目标有效时返回 `valid_complete`；需要两个目标时返回 `valid_incomplete`；第二目标可选时返回 `valid_complete_or_continue`。达到两个目标的上限后，查询应返回 `invalid` 或 `valid_complete`。

检查第二目标时，以第一目标合法为调用前提，查询可直接采用第一目标，不必重复检查，也不要求调用方实际调用过前一步。特技定义仍可拒绝不允许的目标数量。目标或相关对局条件改变后，调用方须重新保证第一目标合法。

[`technique_targets_validate`](../../executor/execution_view/action_selection/technique_targets_validate.md) 接收不定长目标 span，只采用前两个元素并补齐未提供的位置；后续元素忽略。直接构造查询时按顺序填写目标，未选的位置保留为空。本查询不验证支付，也不提交特技使用。
