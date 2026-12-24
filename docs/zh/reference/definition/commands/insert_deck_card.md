[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **insert_deck_card**

# givm::insert_deck_card

定义于头文件 `<givm/definition.hpp>`

```cpp
inline constexpr std::int32_t random_deck_position = std::numeric_limits<std::int32_t>::min();

struct insert_deck_card;
```

向牌堆插入指定牌的命令。它适用于准备初始牌堆，或由游戏效果向牌堆添加指定牌。

## 成员类型

| | |
| --- | --- |
| `input_type` | [`insert_deck_card_input`](../command_inputs/insert_deck_card_input.md)，动态模式下的输入类型 |
| [`error_type`](#编译检查) | `insert_deck_card_error` 的别名，即本命令的编译检查错误类型 |

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `player` | [`player_id`](../../table/player_id.md) | 接收牌的玩家 |
| `definition` | `optional_card_definition_id` | 要插入的牌定义。留空时使用动态输入 |
| `position` | `std::int32_t` | 插入位置，初始为 -1，即牌堆顶 |

指定 `definition` 时，命令向 `player` 的牌堆插入一张牌。留空时，命令消费一个 [`insert_deck_card_input`](../command_inputs/insert_deck_card_input.md)，按输入顺序向同一玩家的牌堆插入零张或多张牌，忽略命令自身的 `player` 和 `position`。双方各自插入时使用两条命令。

## 编译检查

```cpp
struct insert_deck_card_error;
```

`insert_deck_card::error_type` 是 `givm::insert_deck_card_error` 的别名。`insert_deck_card_error` 是本命令的结构化编译错误，`insert_deck_card_error::reason` 是原因枚举。[`compile`](../../executor/compile.md) 根据本次定义集合与程序种类检查以下条件，并收集相应的结构化错误。

### 错误原因

| | |
| --- | --- |
| `dynamic_input_in_root` | 初始化或回合根流程使用了动态输入模式 |
| `invalid_player` | `player.index()` 不是固定席位 `0` 或 `1` |
| `invalid_definition` | `definition` 的定义 ID 数值超出本次编译集合的 `card_definition` 定义数量 |

### `insert_deck_card_error` 的成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `cause` | `reason` | 上表中的错误原因 |
| `value` | `std::uint64_t` | 出错的 `player.index()` 或定义 ID 的 `value()` |
| `limit` | `std::size_t` | `invalid_definition` 对应类别的定义数量，即有效 ID 数值范围的上界（不含） |

仅与当前 `cause` 对应的附加成员具有诊断含义。

## 注意

新牌采用其定义已保存的 [`card_initial_state`](../queries/card_initial_state.md) 查询结果，包含卡牌自身费用与元素调和许可。

## 插入位置

`insert_deck_card` 和 [`return_hand_card`](return_hand_card.md) 的固定参数和动态输入共用同一套位置规则。每次插入前，记当前牌堆大小为 `size`，插入下标从牌堆底开始计数。

| `position` | 插入下标 |
| --- | --- |
| `givm::random_deck_position` | 调用一次随机源，取 `std::uint64_t(random()) * (size + 1) >> 32` |
| 非负数 `p` | `p`，其中 `0` 表示牌堆底 |
| 除上述保留值外的负数 `-p-1` | `size - p`，其中 `-1` 表示牌堆顶，`-2` 表示顶牌之下 |

指定偏移时，`p` 不得超过 `size`。随机插入空牌堆也消耗一次随机数。批量插入时，每张牌都使用此前所有插入完成后的牌堆大小。

## 示例

```cpp
#include <array>
#include <cstdint>
#include <print>
#include <string_view>
#include <tuple>
#include <utility>

#include <givm/givm.hpp>

struct card_source
{
    static constexpr auto category = givm::definition_category::card;
    struct definition_type {};
    std::string_view name() const { return "first"; }
    definition_type compile(givm::definition_compile_context&) const { return {}; }
};

struct effect_source
{
    static constexpr auto category = givm::definition_category::card;
    std::string_view name() const { return "second"; }
    auto card_dependencies() const
    { return std::array<std::string_view, 1>{ "first" }; }

    givm::normal_effect compile(givm::definition_compile_context& context) const
    {
        const auto definition = context.resolve_id<givm::definition_category::card>("first");
        return context.add_normal_effect(
            givm::insert_deck_card{ .player = givm::player_id{ 0 }, .definition = definition });
    }

    static givm::normal_effect handle(const givm::normal_effect& entry,
        givm::round_started&, givm::handle_context<givm::deck_card_view>& context, std::uint32_t = 0)
    {
        return context.invoke(entry);
    }
};

int main()
{
    const card_source first{};
    const effect_source second{};
    const auto basics = givm::genshin_impact::reaction_names_3_3_0;
    givm::definition_source_library sources{};
    sources.add(givm::genshin_impact::reaction_sources_3_3_0());
    if(not sources.add(first, second)) return 1;
    auto library_result = compile(sources, basics, std::tuple{},
        std::tuple{
            givm::start_round{}, givm::settle{}, givm::end_game{ .result = givm::game_result::both_loss }
        }, { .mode = givm::compile_mode::normal });
    if(not library_result)
    {
        std::println("{}", error_string(library_result.error()));
        return 1;
    }
    const auto [library, ids] = std::move(*library_result);
    givm::table table{};
    load_deck(table, library,
        givm::linked_deck{ .cards = { ids.get_id<givm::definition_category::card>("second") } },
        givm::linked_deck{});
    givm::executor execution{};
    auto random = []() -> std::uint32_t { return 0; };
    const auto initialized = execution.start(library, table);
    initialized.resume(library, table, random);
    const auto player = table[givm::player_id{ 0 }];
    const auto card = ids.get_id<givm::definition_category::card>("first");
    std::println("牌堆数量: {}", player.deck_card_count());
    std::println("插入指定牌: {}", player.deck_card_definition(1) == card);
}
```

输出

```text
牌堆数量: 2
插入指定牌: true
```
