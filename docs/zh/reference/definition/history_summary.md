[givm](../../reference.md) / [定义](../definition.md) / **历史摘要**

# 历史摘要

定义于头文件 `<givm/definition.hpp>`；编写历史摘要定义源时使用 `<givm/definition_source.hpp>`，读取对局中的历史摘要时使用 `<givm/runtime.hpp>`。

历史摘要是按定义选择的对局记录，例如双方本回合被击倒的次数、整局已经使用的某类卡牌数量。它保存效果实际需要的累计值，不保存全部历史事件，也不属于角色附属、出战状态或其他场上实体。每个牌桌为每项已编译的摘要保留一份独立状态；双方记录可以是摘要中的两个字段，或一个长度为 2 的数组。

需要历史的定义通过 `history_summary_dependencies()` 声明名称依赖。摘要和其他定义一样参与[定义选择与依赖闭包](source_protocol.md#可选的分类与依赖)：只编译选定的定义及其依赖时，未被选中或依赖的摘要不参与对局。后续生成的卡牌可以读取从开局就记录的结果，不要求卡牌在事件发生时已经在手牌中。

## 类

| | |
| --- | --- |
| `definition_category::history_summary` | 历史摘要的定义类别 |
| `history_scalar_field<T>` | 指定数值类型的标量字段描述，保存字段名称 |
| `history_array_field<T>` | 指定数值类型的数组字段描述，保存字段名称和元素数量 |
| [`history_field_descriptor`](#动态字段描述) | 保存一种标量或数组字段描述 |
| `history_field_key<T>` | 摘要更新函数访问自身字段的键 |
| `history_value_key<T>` | 效果或上层代码读取牌桌历史字段的键 |
| [`dynamic_history_key<TKey>`](#动态字段键) | 保存类型在运行时确定的 `TKey<T>` 或 `TKey<T[]>` |
| `history_summary_state` | 一项历史摘要的可写状态视图 |

## 类型别名

| | |
| --- | --- |
| `history_summary_layout` | `std::vector<history_field_descriptor>`，一项摘要的字段描述列表 |
| [`dynamic_history_field`](#动态字段键) | `dynamic_history_key<history_field_key>`，供摘要访问自身字段 |
| [`dynamic_history_value`](#动态字段键) | `dynamic_history_key<history_value_key>`，供牌桌读取历史字段 |

## 函数

| | |
| --- | --- |
| `history_field<T>(name)` | 描述一个标量字段 |
| `history_array<T>(name, count)` | 描述一个指定长度的数组字段 |

`T` 可为 `bool`、`std::int8_t`、`std::uint8_t`、`std::int16_t`、`std::uint16_t`、`std::int32_t`、`std::uint32_t`、`std::int64_t`、`std::uint64_t`、`float` 或 `double`。数组长度可为零，在编译定义库时确定，对局中不改变。读取数组字段的键以 `T[]` 为模板参数；描述数组时仍使用 `history_array<T>`。

## 枚举

`history_value_type` 列出受支持的数值类型。字段描述的具体类型同时确定了数值类型和标量或数组形态。

| | |
| --- | --- |
| `boolean` | `bool` |
| `i8`、`u8` | `std::int8_t`、`std::uint8_t` |
| `i16`、`u16` | `std::int16_t`、`std::uint16_t` |
| `i32`、`u32` | `std::int32_t`、`std::uint32_t` |
| `i64`、`u64` | `std::int64_t`、`std::uint64_t` |
| `f32`、`f64` | `float`、`double` |

## 定义源协议

摘要源沿用普通[定义源协议](source_protocol.md)的名称、标签、依赖与 `compile`，定义类别为 `definition_category::history_summary`。此外必须提供字段描述：

```cpp
givm::history_summary_layout layout(const givm::definition_compile_context& context) const;
```

编译先确定最终定义集合及其 ID，再取得所有摘要的 `layout`，最后调用各定义的 `compile`。因此 `layout` 可以通过 `context.definition_count<Category>()` 按最终定义数量决定数组长度，但此时不能查询历史字段。字段名称须非空且在摘要内唯一，标量字段不提供数组长度。

在摘要自身的 `compile` 中，`context.history_field<T>(name)` 取得 `history_field_key<T>`。其他定义先声明摘要依赖，再通过 `context.resolve_history_field<T>(summary, name)` 取得 `history_value_key<T>`。这些键可以保存在 `compile` 返回的定义数据中，不需要运行时按名称查找。

摘要通过事件响应更新自己的字段，其中 `D` 是本源 `compile` 的返回类型：

```cpp
static void handle(const D& definition, givm::history_summary_state state, const Event& event,
    const givm::table& table, const givm::definition_library& library);
```

`Event` 须属于 `history_subscribed_events`。其中 [`history_summary_initialization`](events/history_summary_initialization.md) 仅供摘要初始化：[`executor::start`](../executor/executor/start.md) 准备好状态空间后同步发送一次，返回前完成全部初始化响应。通常先完成双方 [`load_deck`](../executor/load_deck.md)，让该响应可以读取完整初始牌桌。字段不保证清零，源须在读取前写入有效值；可接受后续首次写入的字段不必在此初始化。摘要之间不得依赖初始化先后；需要共同初始化的数据应放在同一摘要中。

其余可订阅事件均为通知类事件，例如 [`round_started`](events/round_started.md)、[`after_damage`](events/after_damage.md)、[`skill_used`](events/skill_used.md)、[`card_played`](events/card_played.md)。报价、参数检查、伤害计算与濒死等可修改或尚未确认结果的时机不用于摘要更新。摘要不提供普通查询。

静态摘要源通过是否存在相应 `handle` 决定订阅。动态源声明 `static constexpr bool is_dynamic = true;`，并以 `template<class Event> bool can_handle() const` 选择实际提供的响应；此处没有实体 view 模板参数。动态摘要须为全部可订阅事件提供 `can_handle` 和签名正确的静态 `handle`，包括返回 `false` 的事件；构造 `definition_source_view` 时检查完整性，缺少接口或返回类型错误属于 C++ 编译错误。返回 `false` 时不会调用该响应；定义源若自行直接调用该不支持的分支，属于未定义行为。适配器需要的脚本状态可以保存在 `D` 中。

## 更新与读取

内置整理函数安排广播时先更新订阅它的摘要，再调用普通响应，因此普通响应读取的历史包含当前通知。通知暂停和继续不会重复记录。已离场实体响应自己的离场或舍弃通知时，也能读到本次更新。

自定义整理函数使用 [`broadcast`](../executor/settlement_writer/broadcast.md) 时也会在普通响应前更新摘要。使用 [`dispatch`](../executor/settlement_writer/dispatch.md) 时可通过 `pending.record_history()` 指定更新时机，还可用 [`settlement_writer::record_history`](../executor/settlement_writer/record_history.md) 单独安排摘要更新。

内置[整理函数](../executor/settlement_fn.md)生成的 [`after_damage`](events/after_damage.md) 按 `defeated` 统计击倒次数。默认规则下，同一目标在每个受伤段各通知一次，这些通知共享当前结算点的伤害汇总和逐击记录，直接累加 `value` 或逐条累计 `hits` 都会重复计入跨段伤害。逐击通知模式下，每次通知仅含一次命中。统计反应次数可订阅 [`after_elemental_reaction`](events/after_elemental_reaction.md)。

不同摘要不应依赖彼此对同一事件的更新先后；需要联合更新的数据应放在同一摘要中。

“本回合”记录应区分记录所属回合与当前 `table.state().round_number`。自动回合推进先增加回合数，`round_started` 通知则在投骰之后；若条件在投骰期间也要读取本回合记录，不能只依靠该通知清零。可以同时记录回合编号，更新时发现编号改变便重置计数，读取时将旧回合的记录视为零。

摘要函数的事件、牌桌和定义库参数均只读，返回值为 `void`；函数不取得随机源，也不提交效果程序。通过 `state[key]` 只能修改当前摘要的字段：标量返回 `T&`，数组返回 `std::span<T>`。

向历史摘要发送通知或初始化事件时，所有响应均在当前调用中同步完成，不产生输入等待或可观察的执行状态。

效果通过只读牌桌的 `table[key]` 读取 `history_value_key<T>`：标量返回 `const T&`，数组返回 `std::span<const T>`。上层可以通过 `library.history_field<T>(summary_id, name)` 取得相同的读取键。键须用于产生它的定义库及配套牌桌；不要使用默认构造或不匹配的键。复制牌桌会独立复制摘要状态，修改副本不影响原牌桌。

两种键都提供 `value_type = T`，以及返回 `std::size_t` 的 `offset()` 和 `count()`。`history_field_key<T>::offset()` 是字段在本摘要中的字节偏移，`history_value_key<T>::offset()` 是字段在牌桌历史区中的字节偏移；二者不能互换。`count()` 是元素数量，标量恒为 1，数组长度随键保存。

## 动态字段描述

编译前用 `history_scalar_field<T>` 或 `history_array_field<T>` 构造 `history_field_descriptor`。也可以将 `history_field<T>(name)` 或 `history_array<T>(name, count)` 的结果直接加入 `history_summary_layout`。描述对象拥有字段名，数组描述还保存元素数量。

`descriptor.visit(fn)` 将当前标量或数组描述的引用传给 `fn` 并返回调用结果。通过常量对象访问时传入只读引用。各描述均有 `name` 和类型别名 `value_type`，标量对应 `T`，数组对应 `T[]`。只有数组描述提供 `count`。

## 动态字段键

```cpp
template<template<class> class TKey>
class dynamic_history_key;

using dynamic_history_field = dynamic_history_key<history_field_key>;
using dynamic_history_value = dynamic_history_key<history_value_key>;
```

省略查询的模板参数时，`context.history_field(name)` 返回 `dynamic_history_field`，`context.resolve_history_field(summary, name)` 和 `library.history_field(summary_id, name)` 返回 `dynamic_history_value`。也可以用对应的强类型键构造动态键。默认构造的键不能用于访问状态。

| 用法 | 说明 |
| --- | --- |
| `key.holds<T>()` | 判断字段的 `value_type` 是否为 `T` |
| `key.get_if<T>()` | 返回 `const TKey<T>*`，类型不符时返回空指针 |
| `key.get<T>()` | 按值取出 `TKey<T>`，要求 `key.holds<T>()` 为真 |
| `key.visit(fn)` | 将当前强类型键的只读引用传给 `fn`，返回调用结果 |

这里的 `T` 直接填写字段类型。例如 `field.get<std::uint32_t>()` 取得标量键，`field.get<std::uint32_t[]>()` 取得数组键。字段类型不确定时先用 `get_if` 或 `visit`。动态键和字段描述的访问函数都须覆盖全部受支持的类型，并保持各次调用的返回类型和值类别一致。

## 编译错误

空字段名、重名、布局长度溢出，以及编译上下文中字段不存在、类型或数组形态不符、访问阶段错误、未声明摘要依赖，均记录为 [`compile_error`](../executor/compile_error.md)，由最终 `compile` 返回。失败查询得到的无效键不得用于访问状态。字段的数值类型与标量/数组形态由 C++ 类型表示，无需运行时验证类型枚举。

编译后调用 `library.history_field` 须保证摘要 ID、字段名称、类型和数组形态正确。未定义 `NDEBUG` 时，违反这些条件会抛出 [`history_access_error`](../executor/history_access_error.md)，可读取具体原因或用 `what()` 取得文本；发布构建中违反约定属于未定义行为。

## 示例

```cpp
#include <utility>
#include <cstdint>
#include <print>
#include <string_view>
#include <tuple>

#include <givm/givm.hpp>

struct defeats_source
{
    static constexpr auto category = givm::definition_category::history_summary;

    std::string_view name() const { return "角色击倒累计"; }

    givm::history_summary_layout layout(const givm::definition_compile_context&) const
    {
        givm::history_field_descriptor counts = givm::history_array<std::uint32_t>("次数", 2);
        return { counts };
    }

    givm::history_field_key<std::uint32_t[]> compile(givm::definition_compile_context& context) const
    {
        return context.history_field<std::uint32_t[]>("次数");
    }

    static void handle(const givm::history_field_key<std::uint32_t[]>& counts,
        givm::history_summary_state state, const givm::history_summary_initialization&,
        const givm::table&, const givm::definition_library&)
    {
        for(auto& count : state[counts]) count = 0;
    }

    static void handle(const givm::history_field_key<std::uint32_t[]>& counts,
        givm::history_summary_state state, const givm::after_damage& event,
        const givm::table&, const givm::definition_library&)
    {
        if(event.defeated) ++state[counts][event.target.player_id().index()];
    }
};

int main()
{
    const defeats_source summary{};
    const auto basics = givm::genshin_impact::reaction_names_3_3_0;
    givm::definition_source_library sources{};
    sources.add(givm::genshin_impact::reaction_sources_3_3_0());
    if(not sources.add(summary)) return 1;
    auto library_result = compile(sources, basics, std::tuple{}, std::tuple{}, { .mode = givm::compile_mode::normal });
    if(not library_result)
    {
        std::println("{}", error_string(library_result.error()));
        return 1;
    }
    const auto [library, ids] = std::move(*library_result);
    givm::table table;
    load_deck(table, library, {}, {});
    givm::executor execution;
    execution.start(library, table);
    const auto id = ids.get_id<givm::definition_category::history_summary>(summary.name());
    const givm::dynamic_history_value counts = library.history_field(id, "次数");
    if(const auto* key = counts.get_if<std::uint32_t[]>())
        std::println("玩家0累计被击倒次数: {}", table[*key][0]);
}
```

输出

```text
玩家0累计被击倒次数: 0
```
