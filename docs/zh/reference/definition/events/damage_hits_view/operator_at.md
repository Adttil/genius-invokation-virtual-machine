[givm](../../../../reference.md) / [定义](../../../definition.md) / [事件](../../events.md) / [damage_hits_view](../damage_hits_view.md) / **operator[]**

# givm::damage_hits_view::operator[]

按从零开始的下标读取[一次命中](../damage_hit.md)。要求 `index < size()`。索引按照汇总中的顺序排列，其他目标的命中不会占用下标。

```cpp
const damage_hit& operator[](std::size_t index) const noexcept;
```
