[givm](../../reference.md) / [牌桌](../table.md) / **reaction_id**

# givm::reaction_id

定义于头文件 `<givm/table.hpp>`。

反应映射中一个槽位的身份，由映射所属玩家及基础反应槽位组成。它不表示某一次反应，也不随角色死亡而失效。

```cpp
class reaction_id;
```

使用 `reaction_id{player, slot}` 指定玩家和槽位，分别以 `player_id()` 和 `slot()` 读取。玩家必须有效，槽位必须是 17 个基础反应之一。需要表示没有反应时，使用 `optional_reaction_id`。

通过 `table[id]` 取得 [`reaction_view`](reaction_view.md)，读取该玩家此槽位的实际反应定义。[`reaction_ownership`](../executor/reaction_ownership.md) 决定按目标对手或实际引发者选择映射。
