[givm](../../reference.md) / [牌桌](../table.md) / **card_status_id**

# givm::card_status_id

定义于头文件 `<givm/table.hpp>`

指向手牌或牌堆中卡牌的附属状态的非空 ID。用 [`variant_entity_id`](variant_entity_id.md) 的接口判断类别并取得对应的 [`hand_card_status_id`](hand_card_status_id.md) 或 [`deck_card_status_id`](deck_card_status_id.md)。卡牌转移后应在新的区域重新取得 ID。

```cpp
using card_status_id = variant_entity_id<entity_category::hand_card_status, entity_category::deck_card_status>;
```
