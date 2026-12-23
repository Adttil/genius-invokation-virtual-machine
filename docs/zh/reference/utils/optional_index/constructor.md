[givm](../../../reference.md) / [通用工具](../../utils.md) / [optional_index](../optional_index.md) / **(构造函数)**

# givm::optional_index::(构造函数)

定义于头文件 `<givm/utils/optional_index.hpp>`

```cpp
constexpr optional_index() noexcept = default;
constexpr optional_index(std::size_t index);
```

默认构造得到空值。`std::size_t` 可隐式转换为本类型，传入 0 表示首项。

`index` 须小于 `optional_index::null_value`。在 Debug 构建中，直接传入这个保留值会抛出 `std::invalid_argument`。
