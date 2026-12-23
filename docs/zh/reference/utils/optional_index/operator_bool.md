[givm](../../../reference.md) / [通用工具](../../utils.md) / [optional_index](../optional_index.md) / **operator bool**

# givm::optional_index::operator bool

定义于头文件 `<givm/utils/optional_index.hpp>`

```cpp
constexpr explicit operator bool() const noexcept;
constexpr bool has_value() const noexcept;
```

有索引时返回 `true`，包括索引为 0 的情况。空值返回 `false`。
