[givm](../../reference.md) / [执行](../executor.md) / **definition_selection**

# givm::definition_selection

定义于头文件 `<givm/compile.hpp>`

```cpp
using definition_selection =
    std::array<std::span<const std::string_view>, definition_source_library::definition_count>;
```

一场对局首先需要的定义名称集合，例如双方牌组中出现的卡牌和角色。[编译定义库](compile.md)时，会自动补入同次调用的 [`reaction_definition_names`](../definition/reaction_definition_names.md) 指定的 17 个默认反应定义，以及这些定义和所选定义声明的依赖。通过 [`routine_dependencies()`](../definition/source_protocol.md#例程) 声明的例程也会自动纳入。

## 注意

使用 `static_cast<std::size_t>(T)` 选择类别。每个范围包含该类别的定义名称；默认初始化的选择为空。范围和名称的字符存储须在选择、编译调用期间有效。

## 示例

```cpp
#include <utility>
#include <array>
#include <print>
#include <string_view>
#include <tuple>

#include <givm/givm.hpp>

struct card_source
{
    static constexpr auto category = givm::definition_category::card;

    std::string_view source_name;

    std::string_view name() const { return source_name; }
    int compile(givm::definition_compile_context&) const { return 0; }
};

int main()
{
    const card_source potion{ "恢复药剂" };
    const card_source food{ "恢复料理" };
    const auto basics = givm::genshin_impact::reaction_names_3_3_0;
    givm::definition_source_library sources{};
    sources.add(givm::genshin_impact::reaction_sources_3_3_0());
    if(not sources.add(potion, food)) return 1;
    const std::array<std::string_view, 1> names{ "恢复药剂" };
    givm::definition_selection selection{};
    selection[static_cast<std::size_t>(givm::definition_category::card)] = names;
    auto library_result = compile(sources, basics, selection, std::tuple{},
        std::tuple{ givm::settle{}, givm::end_game{ .result = givm::game_result::both_loss } },
        { .mode = givm::compile_mode::normal });
    if(not library_result)
    {
        std::println("{}", error_string(library_result.error()));
        return 1;
    }
    const auto [library, ids] = std::move(*library_result);
    std::println("包含恢复药剂: {}", ids.has<givm::definition_category::card>("恢复药剂"));
    std::println("包含恢复料理: {}", ids.has<givm::definition_category::card>("恢复料理"));
}
```

输出

```text
包含恢复药剂: true
包含恢复料理: false
```
