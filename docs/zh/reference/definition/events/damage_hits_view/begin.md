[givm](../../../../reference.md) / [定义](../../../definition.md) / [事件](../../events.md) / [damage_hits_view](../damage_hits_view.md) / **begin**

# givm::damage_hits_view::begin

取得指向本次汇总中第一条[命中记录](../damage_hit.md)的迭代器。视图为空时与 [`end()`](end.md) 相等。

```cpp
iterator begin() const noexcept;
```
