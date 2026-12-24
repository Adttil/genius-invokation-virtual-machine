[givm](../../../reference.md) / [执行](../../executor.md) / [definition_compile_context](../definition_compile_context.md) / **find_tag**

# givm::definition_compile_context::find_tag

定义于头文件 `<givm/definition_source.hpp>`

```cpp
optional_tag_id find_tag(std::string_view name) const;
```

查找本次编译集合中存在的标签。未被选入本场规则的定义不参与标签查询。

## 参数

|  |  |
| --- | --- |
| `name` | 要查找的标签名称 |

## 返回值

存在时返回包含该标签 ID 的 [`optional_tag_id`](../../table/optional_tag_id.md)，不存在时返回空值。可以用 `if (tag)` 判断是否找到标签，再通过 `*tag` 取得 `tag_id`。

## 注意

查询不需要依赖声明，也不会把未选择的定义加入编译集合。标签包含入选定义通过 `tags()` 声明的名称和[编译时指定的公开标签](../compile.md)。即使没有定义使用某个公开标签，也能找到它的 ID。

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
    std::string_view name() const { return "治疗检索"; }
    auto tags() const
    { return std::array<std::string_view, 1>{ "治疗" }; }

    auto compile(givm::definition_compile_context& context) const
    {
        const auto tag = context.find_tag("治疗");
        std::println("已取得治疗标签: {}", tag.has_value());
        std::println("存在未登记标签: {}", context.find_tag("未登记").has_value());
        return tag;
    }
};

int main()
{
    const card_source source{};
    const auto basics = givm::genshin_impact::reaction_names_3_3_0;
    givm::definition_source_library sources{};
    if(not sources.add(givm::genshin_impact::reaction_sources_3_3_0())) return 1;
    if(not sources.add(source)) return 1;
    auto library_result = compile(
        sources, basics,
        std::tuple{}, std::tuple{ givm::start_round{}, givm::settle{} }, { .mode = givm::compile_mode::normal }
    );
    if(not library_result)
    {
        std::println("{}", error_string(library_result.error()));
        return 1;
    }
    const auto [library, ids] = std::move(*library_result);
}
```

输出

```text
已取得治疗标签: true
存在未登记标签: false
```
