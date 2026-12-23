[givm](../../../reference.md) / [通用工具](../../utils.md) / [optional_index](../optional_index.md) / **value**

# givm::optional_index::value

定义于头文件 `<givm/utils/optional_index.hpp>`

```cpp
constexpr std::size_t value() const noexcept;
```

读取原始整数。空值返回 `optional_index::null_value`。需要用结果访问容器时，应先确认[有值](operator_bool.md)，再用 [`get()`](get.md) 或 `operator*` 取得索引。
