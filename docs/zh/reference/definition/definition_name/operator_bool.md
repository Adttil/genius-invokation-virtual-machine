[givm](../../../reference.md) / [定义](../../definition.md) / [definition_name](../definition_name.md) / **operator bool**

# givm::definition_name::operator bool

定义于头文件 `<givm/definition_source_interface.hpp>`

```cpp
constexpr explicit operator bool() const noexcept;
```

判断诊断是否指向一项定义。例如，读取[编译位置](../../executor/compile_location.md)时可用 `if (location.source)` 判断是否有相关定义源。

## 返回值

当 `category != definition_category::null` 时返回 `true`。此判断只使用类别，不查找定义库。
