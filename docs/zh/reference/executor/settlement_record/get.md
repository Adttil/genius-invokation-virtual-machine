[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_record](../settlement_record.md) / **get**

# givm::settlement_record::get

按值读取记录携带的 `T` 类型数据。调用前应确保 [`holds<T>()`](holds.md) 为真。例如 `record.get<damage_hit>().target` 给出该次命中实际击中的角色。Debug 构建中，类型不匹配时抛出 `std::invalid_argument`。

```cpp
template<class T>
T get() const;
```
