[givm](../../reference.md) / [牌桌](../table.md) / **character_id**

# givm::character_id

定义于头文件 `<givm/table.hpp>`

```cpp
class character_id;
```

角色在一张牌桌中的身份。使用此 ID 可以通过 [`table::operator[]`](table/operator_subscript.md) 再次取得相应实体。

## 成员函数

| 名称 | 说明 |
| --- | --- |
| [`(构造函数)`](character_id/constructor.md) | 默认构造保持平凡，未初始化的 ID 须先赋值 |
| [`operator=`](character_id/operator_assign.md) | 复制或移动同类 ID |
| [`value`](character_id/value.md) | 取得不含类别标志的完整编码字，供读取或保存 |
| [`index`](character_id/index.md) | 取得当前实体的索引 |
| [`player_id`](character_id/player_id.md) | 取得所属玩家的 ID |
| [`operator==`](character_id/operator_equal.md) | 比较同类 ID 的身份，不检查实体是否在场，也不区分属于哪张牌桌 |

## 非成员函数

```cpp
friend constexpr bool operator==(character_id, character_id) = default;
```

比较编码的身份是否相等；比较不检查实体是否尚未移除。

## 注意

通过 [`load_deck`](../executor/load_deck.md) 初次装载角色时，角色 ID 的 `index()` 与初始位置都等于 `linked_deck::characters` 中的下标。[换位](../definition/commands/swap_character_positions.md)和[插队](../definition/commands/enter_character.md)会改变位置，已有角色的 ID 保持不变。按当前位置查找角色可用 [`player_view::characters<false>()`](player_view/characters.md)。

ID 本身不包含牌桌身份。清理实体后，原有 ID 可能失效；详见[实体的身份与访问](entity_access.md)。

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
    const givm::character_id id = view.id();
    std::println("通过 ID 取得定义: {}", library[table[id].definition_id()].name());
}
```

输出

```text
通过 ID 取得定义: 示例
```
