[givm](../../reference.md) / [通用工具](../utils.md) / **optional_index**

# givm::optional_index

定义于头文件 `<givm/utils/optional_index.hpp>`

```cpp
class optional_index;
```

可为空的索引。例如，[编译诊断](../executor/compile_location.md)可能指向一条具体命令，也可能只与整个定义有关。前者的 `command_index` 从 0 开始计数，后者的 `command_index` 为空。

## 静态成员常量

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `null_value` | `std::size_t` | 表示空值的 `std::numeric_limits<std::size_t>::max()` |

## 成员函数

| | |
| --- | --- |
| [(构造函数)](optional_index/constructor.md) | 构造空值或保存索引 |
| [`operator bool`、`has_value`](optional_index/operator_bool.md) | 判断是否有索引 |
| [`get`、`operator*`](optional_index/get.md) | 取得非空索引 |
| [`value`](optional_index/value.md) | 读取原始整数，包括空值编码 |
| [`operator==`](optional_index/operator_equal.md) | 比较两个可空索引 |

## 示例

```cpp
#include <print>
#include <givm/utils/optional_index.hpp>

int main()
{
    constexpr givm::optional_index first = 0;
    constexpr givm::optional_index missing{};
    static_assert(missing.value() == givm::optional_index::null_value);
    std::println("第一项的索引为 {}", first.get());
    std::println("是否指定索引 {}", missing.has_value());
}
```

输出

```text
第一项的索引为 0
是否指定索引 false
```
