[givm](../../../../reference.md) / [执行](../../../executor.md) / [definition_compile_context](../../definition_compile_context.md) / [definition_view](../definition_view.md) / **operator bool**

# givm::definition_compile_context::definition_view::operator bool

定义于头文件 `<givm/definition_source.hpp>`

```cpp
explicit operator bool() const noexcept;
```

判断视图是否指向本次编译中的一项定义。可以直接在条件中使用 [`find_definition`](../find_definition.md) 的返回值。

## 返回值

视图有对应定义时返回 `true`，空视图返回 `false`。
