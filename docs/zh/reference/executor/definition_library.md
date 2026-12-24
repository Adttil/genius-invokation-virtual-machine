[givm](../../reference.md) / [执行](../executor.md) / **definition_library**

# givm::definition_library

定义于头文件 `<givm/runtime.hpp>`

```cpp
class definition_library;
```

一场对局使用的卡牌、角色和其他实体的定义集合，以及这场对局应当遵循的流程。实体具有相同定义时，便具有相同的基础规则和事件响应能力；它们各自在对局中的变化由牌桌记录。

## 成员类型

|  |  |
| --- | --- |
| [`definition_view`](definition_library/definition_view.md) | 一项定义的只读视图 |

## 成员函数

|  |  |
| --- | --- |
| [`operator[]`](definition_library/operator_at.md) | 查看指定定义 |
| [`name`](definition_library/name.md) | 取得定义名称 |
| [`definition_count`](definition_library/definition_count.md) | 取得指定类别的定义数量 |
| [`tag_count`](definition_library/tag_count.md) | 取得标签数量 |
| [`tag_name`](definition_library/tag_name.md) | 取得标签名称 |
| [`skill_flags`](definition_library/skill_flags.md) | 取得技能或附属定义标签指定的固有性质 |
| [`using_skill_flags`](definition_library/using_skill_flags.md) | 读取使用技能时的性质 |
| [`used_skill_flags`](definition_library/used_skill_flags.md) | 在技能使用后读取当前有效的性质 |
| [`is_hidden_skill`](definition_library/is_hidden_skill.md) | 判断技能是否从行动候选中隐藏 |
| [`is_preparing_skill`](definition_library/is_preparing_skill.md) | 判断附属是否代表准备技能 |
| [`equipment_type`](definition_library/equipment_type.md) | 取得附着实体定义的装备类别 |
| [`remove_at_zero_usages`](definition_library/remove_at_zero_usages.md) | 检查召唤物定义是否按零次数离场 |
| [`is_control`](definition_library/is_control.md) | 检查附属定义是否属于控制效果 |
| [`is_controlled`](definition_library/is_controlled.md) | 检查角色是否处于控制状态 |
| [`is_control_immune`](definition_library/is_control_immune.md) | 检查角色是否免疫控制附属与效果切人 |
| [`has_tag`](definition_library/has_tag.md) | 检查定义是否具有一个标签 |
| [`has_all_tags`](definition_library/has_all_tags.md) | 检查定义是否具有全部标签 |
| [`has_any_tag`](definition_library/has_any_tag.md) | 检查定义是否具有任一标签 |
| [`matches_tags`](definition_library/matches_tags.md) | 按必需与排除标签检查定义 |
| [`can_handle`](definition_library/can_handle.md) | 检查定义能否响应事件 |
| [`handle`](definition_library/handle.md) | 请求定义响应事件 |
| [`query`](definition_library/query.md) | 取得定义的规则信息或检查结果 |
| [`history_field<T>(summary_id, name)`](../definition/history_summary.md#更新与读取) | 取得牌桌历史字段的读取键 |
| [`reaction_owner`](definition_library/reaction_owner.md) | 取得反应映射的选择规则 |
| [`settlement`](definition_library/settlement.md) | 取得结算点使用的整理函数 |
| [`simultaneous_defeat`](definition_library/simultaneous_defeat.md) | 取得双方同段全员被击倒时的胜负规则 |
| [`dying`](definition_library/dying.md) | 取得段收尾时的濒死广播顺序 |
| [`default_reaction_id`](definition_library/default_reaction_id.md) | 取得一个槽位的默认反应定义 ID |

## 注意

通过 [`compile`](compile.md) 创建。配套 ID 与效果入口应始终用于产生它们的定义库或其副本，不能混用于独立重新编译的库；定义视图的使用期不能超出所属定义库的生命期。牌桌不持有定义库，执行时由调用方显式传入配套的库。名称和标签的字符存储仍须保持有效。

`history_field<T>` 的摘要 ID 为 `definition_id<givm::definition_category::history_summary>`；返回 `history_value_key<T>`，可通过配套牌桌的 `table[key]` 读取。数组使用 `T[]`。省略模板参数时返回 [`dynamic_history_value`](../definition/history_summary.md#动态字段键)。可用 `get_if<T>()` 或 `visit(fn)` 取得强类型键。摘要 ID、字段名称、类型和数组形态须匹配；未定义 `NDEBUG` 时，不符会抛出 [`history_access_error`](history_access_error.md)，发布构建中违反约定属于未定义行为。编译上下文的同名查询则将错误记录到编译结果中。详见[历史摘要](../definition/history_summary.md)。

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

    std::string_view name() const { return "恢复药剂"; }
    auto tags() const { return std::array<std::string_view, 1>{ "治疗" }; }
    int compile(givm::definition_compile_context&) const { return 0; }
};

int main()
{
    const card_source source{};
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
    const auto card = ids.get_id<givm::definition_category::card>("恢复药剂");
    std::println("卡牌名称: {}", library.name(card));
    std::println("具有治疗标签: {}", library.has_tag(card, ids.get_tag_id("治疗")));
}
```

输出

```text
卡牌名称: 恢复药剂
具有治疗标签: true
```

## 公开标签

[`public_tag_count`](definition_library/public_tag_count.md) 返回公开标签前缀的长度。 [`public_tags`](definition_library/public_tags.md) 取得定义或隐藏手牌的只读标签前缀。
