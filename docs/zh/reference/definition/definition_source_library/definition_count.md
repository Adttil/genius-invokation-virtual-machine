[givm](../../../reference.md) / [定义](../../definition.md) / [definition_source_library](../definition_source_library.md) / **definition_count**

# givm::definition_source_library::definition_count

定义于头文件 `<givm/definition_source_interface.hpp>`

```cpp
static constexpr std::size_t definition_count = static_cast<std::size_t>(definition_category::null);
```

定义系统支持的类别数量，包括例程和历史摘要等没有对应实体的定义类别。可用于为每个类别准备统计或配置项。

## 示例

```cpp
#include <array>
#include <cstddef>
#include <print>

#include <givm/givm.hpp>

int main()
{
    std::array<std::size_t, givm::definition_source_library::definition_count> selected_counts{};
    selected_counts[static_cast<std::size_t>(givm::definition_category::card)] = 30;
    std::println("共有 {} 类定义", selected_counts.size());
    std::println("计划选择 {} 张卡牌", selected_counts[static_cast<std::size_t>(givm::definition_category::card)]);
}
```

输出

```text
共有 11 类定义
计划选择 30 张卡牌
```
