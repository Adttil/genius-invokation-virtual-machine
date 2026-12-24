[givm](../../../../reference.md) / [定义](../../../definition.md) / [事件](../../events.md) / [damage_hits_view](../damage_hits_view.md) / **front**

# givm::damage_hits_view::front

读取首击的[详细记录](../damage_hit.md)。要求视图非空。`event.hits.front().flags` 与 `event.first_flags` 一致。

```cpp
const damage_hit& front() const noexcept;
```
