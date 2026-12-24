[givm](../../../reference.md) / [牌桌](../../table.md) / [player_view](../player_view.md) / **characters**

# givm::player_view::characters

定义于头文件 `<givm/table.hpp>`

```cpp
template<bool SkipErased = true>
constexpr auto characters() const;
```

从队首开始，按当前位置遍历该玩家的角色。换位或插队后，遍历顺序随之改变。

## 模板参数

|  |  |
| --- | --- |
| `SkipErased` | 是否跳过已经移除的实体，默认为 true |

## 返回值

产生 [`character_view`](../character_view.md) 的范围。

## 注意

`characters<false>()[position]` 直接取得该位置的角色。已知角色 ID 时，使用 `table[id]` 取得角色，通过 `table[id].state().position` 读取其当前位置。已击倒但仍在场的角色仍占据位置。

遍历所得访问对象的存活约定见[实体的身份与访问](../entity_access.md)。

## 示例

```cpp
#include <utility>
#include <cstdint>
#include <print>
#include <ranges>
#include <string_view>
#include <tuple>

#include <givm/givm.hpp>

struct example_source
{
    static constexpr auto category = givm::definition_category::character;
    struct definition_type {};
    std::string_view name() const { return "示例"; }
    definition_type compile(givm::definition_compile_context&) const { return {}; }

    static givm::character_state query(const definition_type&, const givm::character_initial_state&)
    {
        return { .max_health = 10, .health = 10 };
    }
};

int main()
{
    example_source source{};
    const auto basics = givm::genshin_impact::reaction_names_3_3_0;
    givm::definition_source_library sources{};
    sources.add(givm::genshin_impact::reaction_sources_3_3_0());
    if(not sources.add(source)) return 1;
    auto library_result = compile(
        sources, basics,
        std::tuple{}, std::tuple{}, { .mode = givm::compile_mode::normal });
    if(not library_result)
    {
        std::println("{}", error_string(library_result.error()));
        return 1;
    }
    const auto [library, ids] = std::move(*library_result);
    const auto definition = ids.get_id<givm::definition_category::character>("示例");
    givm::table table{};
    load_deck(table, library, givm::linked_deck{ .characters = { definition } }, {});

    const givm::character_view view = table[givm::character_id{ givm::player_id{ 0 }, 0 }];
    for(const auto character : view.player().characters())
    {
        std::println("角色生命值: {}", character.state().health);
    }
}
```

输出

```text
角色生命值: 10
```
