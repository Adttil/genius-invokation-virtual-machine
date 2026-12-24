[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **defer_effect**

# givm::defer_effect

定义于头文件 `<givm/definition.hpp>`

```cpp
struct defer_effect
{
    using error_type = defer_effect_error;
    using input_type = defer_effect_input;

    fixed_defer_effect_input input{};
};
```

登记一个延迟效果。执行器在当前结算域的下一个结算点按[整理函数](../../executor/settlement_fn.md)安排的位置执行它。

## 成员类型

| | |
| --- | --- |
| `error_type` | 本命令的编译检查错误 `defer_effect_error` |
| `input_type` | 目标入口及其参数的输入 [`defer_effect_input`](../command_inputs/defer_effect_input.md) |

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `input` | [`fixed_defer_effect_input`](../fixed_defer_effect_input.md) | 固定目标入口及参数；其中入口为空时由动态输入整体指定 |

## 注意

`defer_effect{}` 消费一个动态输入，通过 [`defer_invoke`](../defer_invoke.md) 同时提供目标入口和参数，例如 `return context.invoke(parent, defer_invoke(child, input_a, input_b));`。

固定形式为 `defer_effect{fixed_defer_invoke(child, input_a, input_b)}`。它不占用动态输入位置。编译器检查参数的数量、类型、顺序和嵌套关系，再复制目标入口和全部参数字节，之后不再依赖命令对象。不需要参数时使用 `fixed_defer_invoke(child)`。固定和动态形式均整体指定入口与参数。

可以延迟执行通过 [`add_effect`](../../executor/definition_compile_context/add_effect.md) 或具名接口登记的普通效果和预览效果。立即效果不能作为延迟目标。每个延迟效果在返回前自动完成末段收尾及派生结算，执行器忽略其返回编号。

延迟保存的是已选入口和已准备的参数，不会重新调用登记者的 `handle`。[`defer_invoke`](../defer_invoke.md) 先拥有参数和数组内容；动态提交在 [`invoke`](../../executor/handle_context/invoke.md) 时复制这份快照，固定形式则在编译时复制。目标执行时保留登记该命令时的本方归属。

若需等到结算时再由定义读取牌桌并选择效果，可以使用 [`defer_routine`](defer_routine.md)。

普通效果和实际执行的预览效果可以显式调用 [`settle`](settle.md)，并在返回前自动结算尚未处理的记录。立即效果向外层当前段登记，返回时不结算。根程序须显式调用 `settle`。延迟效果也可以继续登记其他延迟效果。

## 编译检查

`defer_effect_error` 包含 `reason cause`，其中 `reason::dynamic_input_in_root` 表示初始化或回合根程序采用了动态形式。根程序仅能使用固定形式，目标效果所需参数通过 `fixed_defer_invoke` 完整提供。

Debug 和 Release 编译均检查固定入口及参数，包括嵌套延迟参数。不匹配时返回 [`fixed_effect_input_error`](../../executor/fixed_effect_input_error.md)。响应时的动态输入仅在 Debug 的 [`invoke`](../../executor/handle_context/invoke.md) 中检查，失败时抛出 [`effect_input_error`](../../executor/effect_input_error.md)。

## 示例

```cpp
#include <cstdint>
#include <print>
#include <string_view>
#include <tuple>
#include <utility>

#include <givm/givm.hpp>

struct delayed_dice_source
{
    static constexpr auto category = givm::definition_category::card;
    struct definition_type
    {
        givm::normal_effect first;
        givm::normal_effect delayed;
    };

    std::string_view name() const { return "延迟产骰"; }

    definition_type compile(givm::definition_compile_context& context) const
    {
        return {
            context.add_normal_effect(std::tuple{
                givm::defer_effect{}, givm::return_response{ .index = 1 }
            }),
            context.add_normal_effect(std::tuple{
                givm::add_dice{}, givm::return_response{ .index = 7 }
            })
        };
    }

    static givm::normal_effect handle(
        const definition_type& data, givm::round_started&,
        givm::handle_context<givm::deck_card_view>& context,
        std::uint32_t response_index = 0)
    {
        if(response_index == 1)
        {
            std::println("再次响应时的骰子数: {}", context.entity().player().state().dice.total());
            return {};
        }
        givm::dice_counts dice{};
        dice[givm::elemental_dice::pyro] = 1;
        return context.invoke(data.first,
            givm::defer_invoke(data.delayed,
                givm::add_dice_input{ context.entity().player().id(), dice }));
    }
};

int main()
{
    const delayed_dice_source source{};
    const auto basics = givm::genshin_impact::reaction_names_3_3_0;
    givm::definition_source_library sources{};
    sources.add(givm::genshin_impact::reaction_sources_3_3_0());
    if(not sources.add(source)) return 1;
    auto result = compile(sources, basics, std::tuple{},
        std::tuple{ givm::start_round{}, givm::settle{}, givm::end_game{ givm::game_result::both_loss } },
        { .mode = givm::compile_mode::normal });
    if(not result)
    {
        std::println("{}", error_string(result.error()));
        return 1;
    }
    const auto [library, ids] = std::move(*result);
    givm::table table{};
    load_deck(table, library,
        givm::linked_deck{ .cards = { ids.get_id<givm::definition_category::card>(source.name()) } }, {});
    givm::executor execution{};
    auto random = []() -> std::uint32_t { return 0; };
    const auto initialized = execution.start(library, table);
    initialized.resume(library, table, random);
    std::println("最终骰子数: {}", table[givm::player_id{ 0 }].state().dice.total());
}
```

输出

```text
再次响应时的骰子数: 1
最终骰子数: 1
```

延迟效果返回的 7 被忽略；父响应返回的 1 在延迟产骰完整结束后才用于下一次 `handle`。
