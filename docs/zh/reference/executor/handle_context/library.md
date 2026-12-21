[givm](../../../reference.md) / [执行](../../executor.md) / [handle_context](../handle_context.md) / **library**

# givm::handle_context::library

定义于头文件 `<givm/definition_source.hpp>`

```cpp
const definition_library& library() const noexcept;
```

取得本次对局使用的 [`definition_library`](../definition_library.md) 的只读引用。普通、立即和预览响应均可调用。

## 用法

例如，编译时已取得 `tag_id tag`，响应时可调用 `context.library().has_tag(context.entity().definition_id(), tag)` 判断当前响应实体的定义是否带有该标签。实体的定义 ID 和标签 ID 须属于这份定义库。

向具体定义查询规则信息也可以直接使用 [`context.query(id, parameters)`](query.md)，其结果与 `context.library().query(id, parameters)` 相同。
