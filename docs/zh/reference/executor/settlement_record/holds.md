[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_record](../settlement_record.md) / **holds**

# givm::settlement_record::holds

判断本条记录携带的数据是否为 `T`。例如，`record.holds<card_drawn>()` 可以辨认抽牌记录。同一事件类型可用于多种投递方式，收尾工作也可以携带原事件数据，确定工作类别应读取 [`kind()`](kind.md)。

离场和舍弃都属于普通广播，可通过本函数区分具体类型，如 `attachment_removed`。延迟效果和挑选请求没有可由 `get<T>()` 读取的事件，对任意类型都返回假。可直接用 [`forward`](../settlement_writer/forward.md) 保留这些工作。

```cpp
template<class T>
bool holds() const noexcept;
```
