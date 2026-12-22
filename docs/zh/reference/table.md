[givm](../reference.md) / **牌桌**

# 牌桌

牌桌描述一场对局中双方拥有的角色、卡牌、骰子和持续效果，以及它们随对局变化的状态。

定义与实体、ID、只读视图和生命周期见[实体的身份与访问](table/entity_access.md)。

## 类

### 牌桌

|  |  |
| --- | --- |
| [`perspective_table_view`](table/perspective_table_view.md) | 按身份读取的牌桌 |
| [`perspective_player_view`](table/perspective_player_view.md) | 静态归属的玩家读取视图 |
| [`hidden_hand_card_view`](table/hidden_hand_card_view.md) | 身份隐藏的对手手牌 |
| [`role`](enums/role.md) | 读取和输入身份 |
| [`table`](table/table.md) | 一场游戏的牌桌 |

### 定义身份与牌组

|  |  |
| --- | --- |
| [`tag_id`](table/tag_id.md) | 已取得的分类标签身份 |
| [`optional_tag_id`](table/optional_tag_id.md) | 允许尚未取得标签的身份 |
| [`definition_id`](table/definition_id.md) | 单一类别的定义身份 |
| [`variant_definition_id`](table/variant_definition_id.md) | 多类别或可空的定义身份 |
| [`linked_deck`](table/linked_deck.md) | 已确定卡牌与角色定义的牌组 |

### 实体视图

|  |  |
| --- | --- |
| [`player_view`](table/player_view.md) | 玩家的只读视图 |
| [`hand_card_view`](table/hand_card_view.md) | 手牌的只读视图 |
| [`deck_card_view`](table/deck_card_view.md) | 牌库卡牌的只读视图 |
| [`hand_card_status_view`](table/hand_card_status_view.md) | 手牌上的状态的只读视图 |
| [`deck_card_status_view`](table/deck_card_status_view.md) | 牌库卡牌上的状态的只读视图 |
| [`support_view`](table/support_view.md) | 支援的只读视图 |
| [`summon_view`](table/summon_view.md) | 召唤物的只读视图 |
| [`combat_status_view`](table/combat_status_view.md) | 出战状态的只读视图 |
| [`character_view`](table/character_view.md) | 角色的只读视图 |
| [`skill_view`](table/skill_view.md) | 技能的只读视图 |
| [`attachment_view`](table/attachment_view.md) | 角色附属实体的只读视图 |
| [`reaction_view`](table/reaction_view.md) | 玩家反应槽位对应定义的只读视图 |

### 实体 ID

[`entity_id<Category>`](table/entity_id.md) 保存单一实体类别的身份；[`variant_entity_id`](table/variant_entity_id.md) 在同样一个 64 位字中保存多个可能类别。下表列出各实体类别的 ID 与跨区域的卡牌 ID 别名。

|  |  |
| --- | --- |
| [`player_id`](table/player_id.md) | 玩家的身份 |
| [`hand_card_id`](table/hand_card_id.md) | 手牌的身份 |
| [`deck_card_id`](table/deck_card_id.md) | 牌库卡牌的身份 |
| [`hand_card_status_id`](table/hand_card_status_id.md) | 手牌上的状态的身份 |
| [`deck_card_status_id`](table/deck_card_status_id.md) | 牌库卡牌上的状态的身份 |
| [`card_id`](table/card_id.md) | 手牌或牌堆中的牌的 ID 别名 |
| [`card_status_id`](table/card_status_id.md) | 两种卡牌附属状态的 ID 别名 |
| [`support_id`](table/support_id.md) | 支援的身份 |
| [`summon_id`](table/summon_id.md) | 召唤物的身份 |
| [`combat_status_id`](table/combat_status_id.md) | 出战状态的身份 |
| [`character_id`](table/character_id.md) | 角色的身份 |
| [`skill_id`](table/skill_id.md) | 技能的身份 |
| [`attachment_id`](table/attachment_id.md) | 角色附属实体的身份 |
| [`reaction_id`](table/reaction_id.md) | 玩家与基础反应槽位组成的身份 |

### 状态与参数

|  |  |
| --- | --- |
| [`table_state`](table/table_state.md) | 双方共享的对局状态，用于记录当前回合和行动归属 |
| [`player_state`](table/player_state.md) | 一位玩家的骰子和出战角色状态 |
| [`character_state`](table/character_state.md) | 角色在对局中的生命值、充能和元素附着 |
| [`support_state`](table/support_state.md) | 支援的层数与本回合剩余次数 |
| [`summon_state`](table/summon_state.md) | 召唤物的效果量和剩余可用次数 |
| [`combat_status_state`](table/combat_status_state.md) | 出战状态在对局中使用的计数状态 |
| [`attachment_state`](table/attachment_state.md) | 角色附属实体在对局中使用的计数状态 |
| [`skill_state`](table/skill_state.md) | 技能在对局中使用的计数状态 |
| [`status_state`](table/status_state.md) | 卡牌状态在对局中使用的计数状态 |
| [`card_state`](table/card_state.md) | 卡牌自身的费用及是否允许元素调和 |
| [`action_cost_requirement`](table/action_cost_requirement.md) | 行动的骰子、充能费用与速度 |
| [`history_summary_state`](definition/history_summary.md#更新与读取) | 一项历史摘要的可写状态视图 |
| [`history_field_key`](definition/history_summary.md#类) | 摘要自身字段的访问键 |
| [`history_value_key`](definition/history_summary.md#类) | 牌桌历史字段的读取键 |
| [`dynamic_history_key`](definition/history_summary.md#动态字段键) | 保存类型在运行时确定的历史字段键 |
| [`dynamic_history_field`](definition/history_summary.md#动态字段键) | 保存摘要自身的字段键 |
| [`dynamic_history_value`](definition/history_summary.md#动态字段键) | 保存牌桌的历史读取键 |

历史摘要由配套定义库决定，在 [`executor::start`](executor/executor/start.md) 时通过初始化事件准备，通常先装载双方牌组；上层和效果通过 `table[key]` 读取标量或数组。摘要随牌桌独立复制，只有摘要自身的事件处理函数能够修改其字段。详见[历史摘要](definition/history_summary.md)。

## 类型别名

### 定义与标签 ID

|  |  |
| --- | --- |
| [`optional_definition_id`](table/optional_definition_id.md) | 显式允许空值的定义身份 |
| [`optional_entity_id`](table/optional_entity_id.md) | 显式允许空值的实体身份 |
| [`entity_view`](table/entity_view.md) | 实体类别对应的只读视图类型 |
| [`tag_id`](table/tag_id.md) | 分类标签的身份 |

## 常量与函数

|  |  |
| --- | --- |
| [`other_player`](table/other_player.md) | 取得另一方玩家的 ID |
