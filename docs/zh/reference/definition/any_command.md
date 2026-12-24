[givm](../../reference.md) / [定义](../definition.md) / **any_command**

# givm::any_command

定义于头文件 `<givm/definition.hpp>`

```cpp
class any_command;
```

保存一个[核心命令](commands.md)的值。可用不同类型的命令构造 `any_command`，把它们放在同一个数组或容器中，按对局配置组装初始化流程或响应效果。

## 构造

```cpp
constexpr any_command() = default;

template<class T> // T 去掉引用和 cv 限定后为核心命令类型
constexpr any_command(T&& command);
```

默认构造时保存默认构造的 `insert_deck_card`。传入具体命令时按值复制或移动。也可以直接把具体命令赋给已有的 `any_command`。

## 成员函数

| 用法 | 说明 |
| --- | --- |
| `command.holds<T>()` | 判断当前命令类型是否为 `T` |
| `command.get_if<T>()` | 返回指向具体命令的指针，类型不符时返回空指针 |
| `command.get<T>()` | 返回具体命令的引用，类型不符时由标准库抛出 `std::bad_variant_access` |
| `command.visit(fn)` | 将具体命令的引用传给 `fn`，返回其调用结果 |

`T` 为具体命令类型，例如 `givm::draw_cards`。通过常量对象访问时指针或引用指向只读命令。访问函数 `fn` 须能接受所有核心命令类型，且各次调用的返回类型和值类别一致。

## 注意

命令中的 `span` 等借用成员仍引用原数据。相应数据须保持有效，直到接收该序列的 [`compile`](../executor/compile.md) 或 [`add_effect`](../executor/definition_compile_context/add_effect.md) 返回。

## 示例

```cpp
#include <utility>
#include <cstdint>
#include <print>
#include <tuple>
#include <vector>

#include <givm/givm.hpp>

int main()
{
    std::vector<givm::any_command> initialization{};
    initialization.emplace_back(givm::shuffle_deck{ .player = givm::player_id{ 0 } });
    initialization.emplace_back(givm::shuffle_deck{ .player = givm::player_id{ 1 } });
    if(const auto* command = initialization.front().get_if<givm::shuffle_deck>())
        std::println("首先洗牌的玩家: {}", command->player.index());
    const auto basics = givm::genshin_impact::reaction_names_3_3_0;
    givm::definition_source_library sources{};
    sources.add(givm::genshin_impact::reaction_sources_3_3_0());
    auto library_result = compile(
        sources, basics,
        initialization, std::tuple{ givm::start_round{}, givm::settle{} }, { .mode = givm::compile_mode::normal }
    );
    if(not library_result)
    {
        std::println("{}", error_string(library_result.error()));
        return 1;
    }
    const auto [library, ids] = std::move(*library_result);
    givm::table table{ { .max_rounds = 1 } };
    givm::executor execution{};
    auto random = []() -> std::uint32_t { return 0; };
    const auto initialized = execution.start(library, table);
    initialized.resume(library, table, random);
    std::println("初始化操作数量: {}", initialization.size());
    std::println("终局时的回合数: {}", table.state().round_number);
}
```

输出

```text
首先洗牌的玩家: 0
初始化操作数量: 2
终局时的回合数: 2
```
