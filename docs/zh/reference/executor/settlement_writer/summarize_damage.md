[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_writer](../settlement_writer.md) / **summarize_damage**

# givm::settlement_writer::summarize_damage

从一条或一组 [`damage`](../settlement_record_kind.md) 记录创建 [`damage_summary`](../damage_summary.md)。传入的范围应非空、可重复遍历，全部命中必须来自本次整理并指向同一角色。保留给定顺序，首项提供首击来源与首击标志。伤害值饱和累加，类型、标志和反应槽位分别取并集。

单次命中也使用同一个接口。汇总与安排通知分开进行，允许多个通知引用同一组命中。Debug 构建中传入空范围、非命中记录或多个不同目标的命中会抛出 `std::invalid_argument`。

```cpp
damage_summary summarize_damage(settlement_record record);

template<std::ranges::forward_range Range>
requires std::same_as<std::ranges::range_value_t<Range>, settlement_record>
damage_summary summarize_damage(Range&& hits);
```
