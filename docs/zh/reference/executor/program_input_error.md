[givm](../../reference.md) / [执行](../executor.md) / **program_input_error**

# givm::program_input_error

定义于头文件 `<givm/runtime.hpp>`

```cpp
class program_input_error;
```

响应提交或返回效果时违反入口或输入协议的调试异常，直接公开继承 `std::exception`。它保存可读取的结构化原因，`what()` 提供同一错误的文本。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `source` | `const std::optional<definition_name>` | 入口所属定义的类别与名称；不能确定入口时为空 |
| `program_index` | `const std::optional<std::size_t>` | 该定义登记效果的顺序编号，从零开始，不能确定入口时为空 |
| `reason` | `const program_input_error_reason` | [入口或输入协议的具体错误](program_input_error_reason.md) |

## 成员函数

| | |
| --- | --- |
| `const char* what() const noexcept override` | 取得错误文本；指针在异常对象存活且未被销毁期间有效 |

## 构造

```cpp
program_input_error(program_input_error_reason cause,
    std::optional<definition_name> definition = {}, std::optional<std::size_t> program = {});
```

以具体原因及可用的定义、程序位置构造异常。

## 注意

未定义 `NDEBUG` 时，[`invoke`](handle_context/invoke.md) 在写入输入前检查入口、输入和重复提交。[`handle`](definition_library/handle.md) 在响应返回时检查实际返回的入口。调用过 `invoke` 却返回其他入口或空入口时，`reason` 为 `invalid_effect::unexpected_return`，`source` 和 `program_index` 指向已提交的效果。

未调用 `invoke` 时可以直接返回空入口或无需输入的效果。直接返回需要输入的效果会报告 `program_input_count_mismatch`，其中 `actual` 为 `0`。

发布构建不执行上述检查，也不保留相关诊断元数据，违反协议属于未定义行为。异常类型本身在两种构建模式下均可使用。抛出异常时可能已写入输入，或已有事件修改、命令及嵌套响应生效。捕获异常仅用于报告定义错误，不应在原执行现场继续推进。

## 参阅

| | |
| --- | --- |
| [`program_input_error_reason`](program_input_error_reason.md) | 程序提交错误的原因类型 |
| [`error_string`](error_string.md) | 将异常转换为文本 |
