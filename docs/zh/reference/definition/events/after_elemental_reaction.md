[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **after_elemental_reaction**

# givm::after_elemental_reaction

反应事实的只读通知，在判定反应时登记。含 `source`、`target`、`incoming_element`、`reacted_aura`、`reaction_id reaction` 和 `cause`。取消默认后续效果不会删除本事件。

`source` 和 `flags` 保留引发反应的原始来源和该次命中的标志。直接附着时 `flags` 为空。`source_player()` 返回引发玩家，`reaction.slot()` 返回元素组合槽位。[`reaction_ownership`](../../executor/reaction_ownership.md) 选定的映射所属玩家可通过 `reaction.player_id()` 取得，实际定义可通过 `table[event.reaction].definition_id()` 读取。多种扩散和结晶分别保留自己的槽位。

伤害在 `damage_preparation` 后、`damage_calculation` 前判定反应，直接附着在 `elemental_reaction_will_occur` 前判定。判定发生反应时即登记通知，等到结算点才广播。例如扩散冰元素引发超导时，先通知扩散，再通知超导。

每次实际发生的反应只登记一次通知。同一槽位多次触发时逐次通知。同一目标的多段 [`after_damage`](after_damage.md) 可以共享反应槽位集合，这不会重复登记本事件。

## 示例

```cpp
#include <print>
#include <variant>

#include <givm/givm.hpp>

int main()
{
    givm::after_elemental_reaction event{ .source = givm::character_id{}, .target = {}, .incoming_element = givm::element::pyro, .reacted_aura = givm::element_aura::hydro, .reaction = { givm::player_id{ 0 }, givm::elemental_reaction::vaporize } };
    std::println("发生蒸发: {}", event.reaction.slot() == givm::elemental_reaction::vaporize);
    std::println("由独立效果附着: {}", event.cause == givm::element_application_cause::effect);
}
```

输出

```text
发生蒸发: true
由独立效果附着: true
```

## 参阅

| | |
| --- | --- |
| [`apply_element`](../commands/apply_element.md) | 元素附着命令 |
