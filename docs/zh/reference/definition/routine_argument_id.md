[givm](../../reference.md) / [定义](../definition.md) / **routine_argument_id**

# givm::routine_argument_id

定义于头文件 `<givm/definition.hpp>`

```cpp
using routine_argument_id = variant_definition_id<
    definition_category::null, definition_category::card,
    definition_category::card_status, definition_category::support,
    definition_category::summon, definition_category::combat_status,
    definition_category::character, definition_category::skill,
    definition_category::attachment, definition_category::history_summary,
    definition_category::reaction, definition_category::routine>;
```

[`routine_call::definition`](routine_call.md) 的类型。它可以携带任一类别的定义 ID，也可以留空。

通过 [`variant_definition_id`](../table/variant_definition_id.md) 的 `holds` 和 `get` 判断类别并取出具体 ID。例如，确认 `call.definition.holds<givm::card_definition_id>()` 后，可以用 `call.definition.get<givm::card_definition_id>()` 取得卡牌定义 ID。
