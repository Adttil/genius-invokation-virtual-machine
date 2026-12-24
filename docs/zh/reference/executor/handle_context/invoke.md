[givm](../../../reference.md) / [执行](../../executor.md) / [handle_context](../handle_context.md) / **invoke**

# givm::handle_context::invoke

定义于头文件 `<givm/definition_source.hpp>`

```cpp
template<class... T> // 每个 T 均须为核心命令声明的 input_type
[[nodiscard]] effect<Category> invoke(effect<Category> entry, T&&... inputs);

[[nodiscard]] effect<Category> invoke(effect<Category> entry, const effect_inputs& inputs);
```

提交要执行的效果，以及本次效果需要的全部[命令输入](../../definition/command_inputs.md)。普通和立即响应准备接下来执行的效果，预览响应缓存确认操作后才执行的效果。

不需要动态输入时可以直接 `return entry;`，也可以 `return context.invoke(entry);`。其余效果按命令执行顺序逐项传入 `xxx_input` 对象。延迟命令的输入直接使用 [`defer_invoke`](../../definition/defer_invoke.md) 的返回值。Lua 等动态定义源适配器可以通过 [`pack_inputs`](../../definition/pack_inputs.md) 和 [`concat_inputs`](../../definition/concat_inputs.md) 准备 [`effect_inputs`](../../definition/effect_inputs.md)，再一次提交。

## 模板参数

| | |
| --- | --- |
| `T` | 核心命令通过 `input_type` 声明的输入类型；忽略引用和 cv 限定。显式复用为输入别名的事件类型同样可用 |

## 参数

| | |
| --- | --- |
| `entry` | 当前定义库中通过 [`add_effect<Category>`](../definition_compile_context/add_effect.md) 或同类别的具名函数登记的非空入口 |
| `inputs` | 按命令执行顺序排列的输入对象；每个动态命令恰好对应一个对象，固定模式不占输入位置 |

## 返回值

原样返回 `entry`，响应函数须立即将其返回给调用方。

## 异常

未定义 `NDEBUG` 时，违反以下协议会抛出 [`effect_input_error`](../effect_input_error.md)。

- 写入输入前，`invoke` 检查入口、重复提交和输入对象的数量、具体类型与顺序。检查失败时不写入这次输入。
- `handle` 返回时，若调用过 `invoke`，返回值必须与提交的入口相同。返回空入口或其他入口会报告 `invalid_effect::unexpected_return`。此时输入已经写入。
- 若未调用 `invoke`，可以返回空入口。直接返回非空入口时按零个输入校验，缺少输入会报告 `effect_input_count_mismatch`。

发布构建不进行这些检查，也不保留对应诊断元数据，违反输入约定属于未定义行为。异常不会回滚已提交的输入、事件修改或本次推进已执行的其他效果。捕获异常用于定位定义错误，不应在原现场继续推进执行器。

目标实体、资源数量及具体输入值等前提在命令实际执行时检查，错误以 [`command_input_error`](../command_input_error.md) 报告；不会因为提交时尚未满足、但前序命令会使其满足而拒绝提交。

## 注意

入口类别必须与上下文类别一致，不同类别不可互换。类型不匹配时 C++ 编译失败；提交方式没有运行期选择参数。

效果要求的输入对象数量、类型和顺序由编译时的具体命令值决定。数组长度属于本次输入值，不参与类型匹配。例如 `deal_damage_input` 不论包含零条、一条还是多条伤害描述，都占一个输入位置。输入须与命令的 `input_type` 相同；字段相同本身不代表类型兼容，显式别名则是同一个类型。

第一条 [`return_response`](../../definition/commands/return_response.md) 之后的命令不属于有效程序，因此也不要求输入。动态返回输入不得使用 `return_response::dynamic`。提交 [`defer_effect_input`](../../definition/command_inputs/defer_effect_input.md) 时，目标入口和嵌套参数也在 Debug 下按同一规则检查。

入口必须非空并属于当前定义库，每次响应最多调用一次。定义库复制保留入口对应关系，原库的入口可用于其副本；独立重新编译的库不能混用入口。调试构建检查这些条件。

调用时使用 `return context.invoke(entry, set_active_character_input{ target });` 这样的形式。调用可能使事件或执行现场的引用失效，须先完成全部读取。Debug 检查返回入口是否相符，调用后的引用使用和立即返回仍由定义源保证。

普通逐项输入对象在执行现场可能扩容前取得值快照；其中作为命令数组的 span，其内容也在调用时复制，返回后不再借用原数组。源数组须在复制期间保持有效，不能指向可能因本次调用而移动的执行现场。复制数组不会延长其元素中其他借用对象的生命周期。

[`defer_invoke`](../../definition/defer_invoke.md) 和 [`pack_inputs`](../../definition/pack_inputs.md) 已拥有准备好的参数及数组内容；提交它们时复制的是这份快照。它们在提交返回后可以销毁，无须存活到目标程序实际执行。普通逐项调用不要求预先使用 `pack_inputs`。

不需要后续效果时，响应返回空入口（`return {};`），不调用本函数。提交不保证效果立即执行：费用预览只保留效果，未被选择的候选效果不会执行。

返回程序实际执行时，以响应实体所属玩家作为 [`table_state::self_player`](../../table/table_state.md)，供相对效果命令使用；程序完成后恢复外层本方。`invoke` 本身及调用它的 `handle` 不改变本方，费用预览也不会改变它。

## 示例

下例由角色的被动技能响应回合开始，依次提交两次伤害和设置出战的目标。三个动态命令各对应一个输入对象，伤害数组在 `invoke` 调用期间保持有效。

```cpp
#include <utility>
#include <array>
#include <cstdint>
#include <print>
#include <string_view>
#include <tuple>
#include <givm/givm.hpp>

struct passive_skill_source
{
    static constexpr auto category = givm::definition_category::skill;

    std::string_view name() const { return "响应选择出战"; }

    givm::normal_effect compile(givm::definition_compile_context& context) const
    {
        return context.add_normal_effect(std::tuple{ givm::deal_damage{}, givm::deal_damage{}, givm::set_active_character{} });
    }

    static givm::normal_effect handle(
        const givm::normal_effect& entry,
        givm::round_started&, givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
    {
        const auto self = context.entity();
        const std::array first{ givm::damage{ .source = self.id(), .target = self.character().id(),
            .value = 1, .type = givm::damage_type::physical } };
        const std::array second{ givm::damage{ .source = self.id(), .target = self.character().id(),
            .value = 2, .type = givm::damage_type::physical } };
        return context.invoke(entry, givm::deal_damage_input{ first }, givm::deal_damage_input{ second },
            givm::set_active_character_input{ .current = self.character().id() });
    }
};

struct character_source
{
    static constexpr auto category = givm::definition_category::character;
    using definition_type = givm::optional_definition_id<givm::definition_category::skill>;
    std::string_view name() const { return "角色"; }
    auto skill_dependencies() const { return std::array<std::string_view, 1>{ "响应选择出战" }; }
    definition_type compile(givm::definition_compile_context& context) const
    {
        return context.resolve_id<givm::definition_category::skill>("响应选择出战");
    }
    static givm::character_state query(const definition_type&, const givm::character_initial_state&)
    {
        return { .max_health = 10, .health = 10 };
    }
    static definition_type query(const definition_type& skill, const givm::character_initial_skill& query)
    {
        return query.skill_index == 0 ? skill : definition_type{};
    }
};

int main()
{
    const passive_skill_source source{};
    const character_source character{};
    const auto basics = givm::genshin_impact::reaction_names_3_3_0;
    givm::definition_source_library sources{};
    sources.add(givm::genshin_impact::reaction_sources_3_3_0());
    if(not sources.add(source)) return 1;
    if(not sources.add(character)) return 1;
    auto library_result = compile(sources, basics,
        std::tuple{ givm::start_round{}, givm::settle{}, givm::end_game{ .result = givm::game_result::both_loss } },
        std::tuple{}, { .mode = givm::compile_mode::normal });
    if(not library_result)
    {
        std::println("{}", error_string(library_result.error()));
        return 1;
    }
    const auto [library, ids] = std::move(*library_result);
    givm::table table{};
    load_deck(table, library, givm::linked_deck{
        .characters = { ids.get_id<givm::definition_category::character>("角色") }
    }, {});

    givm::executor execution{};
    auto random = []() -> std::uint32_t { return 0; };
    const auto initialized = execution.start(library, table);
    initialized.resume(library, table, random);
    const givm::character_id selected{ givm::player_id{ 0 }, 0 };
    std::println("已按响应输入选择出战: {}", table[givm::player_id{ 0 }].state().active_character == selected);
    std::println("剩余生命: {}", table[selected].state().health);
}
```

输出

```text
已按响应输入选择出战: true
剩余生命: 7
```
