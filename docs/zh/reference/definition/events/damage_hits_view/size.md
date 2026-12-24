[givm](../../../../reference.md) / [定义](../../../definition.md) / [事件](../../events.md) / [damage_hits_view](../damage_hits_view.md) / **size**

# givm::damage_hits_view::size

返回本次通知汇总的命中次数，包含最终伤害为零的命中。即使在多段间共享结果，同一命中在该范围内也只占一项。

```cpp
std::size_t size() const noexcept;
```
