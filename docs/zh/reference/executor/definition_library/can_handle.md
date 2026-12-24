[givm](../../../reference.md) / [执行](../../executor.md) / [definition_library](../definition_library.md) / **can_handle**

# givm::definition_library::can_handle

定义于头文件 `<givm/runtime.hpp>`

```cpp
template<class TEvent, entity_category Entity, definition_category TDefinitionType>
bool can_handle(definition_id<TDefinitionType> id) const noexcept;
```

检查某项定义在指定实体形态下是否能够响应一个事件。例如同一张卡牌处于手牌与牌堆时，可以具有不同的响应能力。

## 模板参数

|  |  |
| --- | --- |
| `TEvent` | 要查询的事件，须属于该 view 的 [`subscribed_events`](../../definition/subscribed_events.md) |
| `Entity` | 响应实体的类别。实体定义采用相应的 [`entity_categories_of`](../../enums/entity_categories_of.md) 中的类别，例程用 `entity_category::player` |
| `TDefinitionType` | 由 ID 推导的定义类别 |

## 参数

|  |  |
| --- | --- |
| `id` | 本定义库中的有效定义 ID |

## 返回值

编译时为这一 view 和事件启用了响应函数时返回 `true`，否则返回 `false`。

## 注意

结果表示定义是否提供响应函数，不代表当前事件一定触发效果；响应函数仍可检查条件后返回空入口。

给定 [`routine_definition_id`](../../table/routine_definition_id.md) 类型的 `id`，可用 `library.can_handle<givm::this_routine_call, givm::entity_category::player>(id)` 查询例程是否提供调用响应。

## 示例

```cpp
#include <cstdint>
#include <utility>
#include <print>
#include <string_view>
#include <tuple>

#include <givm/givm.hpp>

struct support_source
{
    static constexpr auto category = givm::definition_category::support;

    std::string_view name() const { return "重投助手"; }
    int compile(givm::definition_compile_context&) const { return 1; }

    static givm::immediate_effect handle(
        const int& extra_rerolls,
        givm::dice_roll_preparation& event,
        givm::handle_context<givm::support_view, givm::event_category::immediate>& context, std::uint32_t = 0)
    {
        event.reroll_count[0] += extra_rerolls;
        return {};
    }
};

int main()
{
    const support_source source{};
    const auto basics = givm::genshin_impact::reaction_names_3_3_0;
    givm::definition_source_library sources{};
    sources.add(givm::genshin_impact::reaction_sources_3_3_0());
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
    const auto id = ids.get_id<givm::definition_category::support>("重投助手");
    std::println("响应掷骰准备: {}", library.can_handle<givm::dice_roll_preparation, givm::entity_category::support>(id));
    std::println("响应回合结束: {}", library.can_handle<givm::round_ended, givm::entity_category::support>(id));
}
```

输出

```text
响应掷骰准备: true
响应回合结束: false
```
