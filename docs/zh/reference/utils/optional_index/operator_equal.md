[givm](../../../reference.md) / [通用工具](../../utils.md) / [optional_index](../optional_index.md) / **operator==**

# givm::optional_index::operator==

定义于头文件 `<givm/utils/optional_index.hpp>`

```cpp
friend constexpr bool operator==(optional_index, optional_index) noexcept = default;
```

若双方都为空，或双方都有值且索引相等，则返回 `true`。
