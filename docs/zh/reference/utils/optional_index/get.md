[givm](../../../reference.md) / [通用工具](../../utils.md) / [optional_index](../optional_index.md) / **get**

# givm::optional_index::get

定义于头文件 `<givm/utils/optional_index.hpp>`

```cpp
constexpr std::size_t get() const;
constexpr std::size_t operator*() const;
```

取得保存的索引。调用前须保证[有值](operator_bool.md)。Debug 构建中，对空值调用会抛出 `std::invalid_argument`。
