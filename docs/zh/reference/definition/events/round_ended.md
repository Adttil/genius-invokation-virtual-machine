[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **round_ended**

# givm::round_ended

定义于头文件 `<givm/definition.hpp>`

```cpp
struct round_ended;
```

本回合结束的通知。响应者可以结算回合结束时生效的效果。[`end_round`](../commands/end_round.md) 同时登记全场广播与独立收尾工作。内置规则在广播完成后执行收尾，将双方的 [`plunging`](../../enums/plunging_status.md) 设为 `none`。

## 注意

[`trigger_end_phase`](../commands/trigger_end_phase.md) 可在回合中向指定召唤物单播本事件。单播不会执行回合结束的收尾工作。

在 [`end_round`](../commands/end_round.md) 按约定接在双方结束声明之后执行时，广播中的 `table.state().active_player` 是首先结束的玩家，也就是下一回合的先手；`first_ended` 已清除，`round_number` 尚未递增。

## 示例

```cpp
#include <print>
#include <cstdint>
#include <string_view>
#include <tuple>
#include <utility>

#include <givm/givm.hpp>

struct observer_source
{
    static constexpr auto category = givm::definition_category::skill;
    struct definition_type { int* count; };
    int* count;

    std::string_view name() const { return "observer"; }
    definition_type compile(givm::definition_compile_context&) const { return { count }; }

    static givm::normal_effect handle(
        const definition_type& definition,
        givm::round_ended&, givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
    {
        ++*definition.count;
        return {};
    }
};

int main()
{
    int count = 0;
    observer_source source{ &count };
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
    const auto id = ids.get_id<givm::definition_category::skill>("observer");
    std::println("提供此事件的响应: {}", library.can_handle<givm::round_ended, givm::entity_category::skill>(id));
}
```

输出

```text
提供此事件的响应: true
```
