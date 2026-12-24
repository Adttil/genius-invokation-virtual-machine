[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_writer](../settlement_writer.md) / **make_after_damage**

# givm::settlement_writer::make_after_damage

将一次命中或同一角色受到的多次命中整理为 [`after_damage`](../../definition/events/after_damage.md)。返回事件可以直接[广播](broadcast.md)或[单播](send.md)，也可交给 [`dispatch`](dispatch.md) 在选定响应者后安排其他工作。只构造事件不会发送通知。

```cpp
after_damage make_after_damage(settlement_record hit);

template<std::ranges::forward_range Range>
    requires std::same_as<std::ranges::range_value_t<Range>, settlement_record>
after_damage make_after_damage(Range&& hits);
```

提供的[记录](../settlement_record.md)必须是本次整理收到的 `damage`，范围须非空且所有命中的目标相同。`hits` 保留给定顺序，首项提供来源及首击标志。伤害值饱和累加，类型、标志和反应槽位分别取并集。只要其中一击确认击倒，事件的 `defeated` 就为真。若跨段共享汇总但须分别通知各段的击倒，请使用 [`make_after_damage_without_defeat`](make_after_damage_without_defeat.md)。

Debug 构建中传入空范围、非命中记录或多个不同目标的命中会抛出 `std::invalid_argument`。
