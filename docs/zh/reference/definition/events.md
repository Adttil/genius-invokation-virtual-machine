[givm](../../reference.md) / [定义](../definition.md) / **事件**

# 事件

事件描述对局中正在发生或已经完成的事情。实体定义可以响应相关事件，读取通知的数据，或在允许修改的时机调整即将生效的效果。

事件用于实体响应；动态命令通过其声明的 [命令输入](command_inputs.md) 提交参数。输入类型可以显式复用字段相符的事件类型，复用本身不会增加广播。每次触发可以选择响应实体的范围与顺序，不要求所有事件使用统一的广播顺序。

## 事件类别

每个事件通过类内 `static constexpr event_category category` 指定类别：`normal` 事件允许进入事件队列，响应效果各自独立结算；`immediate` 事件在当前流程中立即处理，响应效果不可分段或结算；`preview` 事件用于费用报价，只准备稍后执行的效果。类别不决定响应者范围与顺序，详见 [`event_category`](event_category.md)。

## 全场广播

核心命令采用全场广播时，先处理牌桌 `active_player` 指定的当前行动玩家，再处理对方。每方依次处理：

1. 出战角色的技能与附属实体。
2. 出战状态。
3. 从出战角色的下一位置开始，按循环顺序处理其余角色的技能与附属实体。
4. 召唤物、支援、手牌及其附着状态、牌堆中的牌及其附着状态。

每名角色先处理技能，再按加入顺序处理所有附属实体，包括装备。角色不订阅事件；被动能力通过角色持有的技能参与。没有出战角色时，先处理出战状态，再按角色位置处理各角色的技能与附属实体。召唤物、支援与出战状态按加入顺序处理；手牌和牌堆使用各自公开遍历顺序，每张牌后紧接其附着状态。

普通和立即事件在准备广播时确定候选响应者、各自的定义及响应顺序。仅将事件加入队列时，尚未确定这些信息。广播过程中换位不会改变本次顺序，新建的实体不会加入，已失效的候选在轮到时跳过。

例如，某张手牌在准备广播时使用定义 A，轮到它之前已[换成定义 B](commands/set_card_definition.md)。本次广播仍调用 A 的响应函数，包括按返回编号继续响应的各次调用。响应函数读取的是当前事件和牌桌，因此 `context.entity().definition_id()` 返回 B。此时发起的另一场广播也按 B 判断该牌能否响应。

内置整理函数安排广播时，先更新订阅本通知的[历史摘要](history_summary.md)，再调用普通响应。普通响应读取的摘要已包含当前通知的更新。自定义规则可通过 [`dispatch`](../executor/settlement_writer/dispatch.md) 选择响应者、调整摘要更新时间并在选定响应者后插入其他工作。

具体命令也可以只通知单个实体，或采用其他范围。单实体响应通常在调用开始时确定定义，按返回编号继续响应时沿用该定义。[`this_skill_use`](events/this_skill_use.md) 沿用本次使用技能时确定的定义。订阅能力见 [`subscribed_events`](subscribed_events.md)；具有响应能力不表示一定会参与每次广播。

## 历史摘要初始化

| | |
| --- | --- |
| [`history_summary_initialization`](events/history_summary_initialization.md) | 开始执行对局时，仅发送给历史摘要的初始化事件 |

## 回合与投骰

| | |
| --- | --- |
| [`battle_started`](events/battle_started.md) | 对局首次进入战斗的通知 |
| [`round_started`](events/round_started.md) | 投骰与全部重投完成后的新回合通知 |
| [`action_phase_started`](events/action_phase_started.md) | 本回合行动阶段开始的通知 |
| [`before_action`](events/before_action.md) | 当前行动玩家选择行动前的事件 |
| [`round_end_declared`](events/round_end_declared.md) | 玩家宣布本回合结束的通知 |
| [`round_ended`](events/round_ended.md) | 本回合结束的通知 |
| [`dice_roll_preparation`](events/dice_roll_preparation.md) | 本回合投骰前的准备事件 |
| [`dice_added`](events/dice_added.md) | 元素骰增加完成后的通知 |
| [`dice_removed`](events/dice_removed.md) | 元素骰移除或支付后的通知 |

## 挑选与例程

| | |
| --- | --- |
| [`this_routine_call`](events/this_routine_call.md) | 指定例程为某位玩家处理的调用 |
| [`selected`](events/selected.md) | 玩家挑选的例程及其派生效果结算后的通知 |

## 资源与费用

| | |
| --- | --- |
| [`changing_energy`](events/changing_energy.md) | 角色充能变化前的调整事件 |
| [`energy_changed`](events/energy_changed.md) | 角色充能变化后的通知 |
| [`cost_of_switch`](events/cost_of_switch.md) | 主动切换出战角色的费用计算事件 |
| [`cost_of_skill`](events/cost_of_skill.md) | 技能使用的费用计算事件 |
| [`cost_of_card`](events/cost_of_card.md) | 出牌的费用计算事件 |
| [`elemental_dice_requirement`](../enums/elemental_dice_requirement.md) | 一项行动对元素骰的需求 |
| [`action_cost_requirement`](../table/action_cost_requirement.md) | 一项行动的骰子、充能费用与行动速度 |

## 卡牌与技能

抽牌成功时只广播 [`card_drawn`](events/card_drawn.md)，非抽牌方式加入手牌时使用 [`hand_card_added`](events/hand_card_added.md)。需要响应任意方式加入手牌的定义，应同时响应这两种事件；抽牌时它与仅响应抽牌的定义共同遵循同一次广播的响应顺序，不另设加入手牌的广播阶段。

| | |
| --- | --- |
| [`hand_card_added`](events/hand_card_added.md) | 非抽牌方式加入手牌后的通知 |
| [`card_status_added`](events/card_status_added.md) | 给手牌或牌堆中的牌附加状态后的通知 |
| [`card_drawn`](events/card_drawn.md) | 一张牌抽取完成后的通知 |
| [`this_hand_card_discard`](events/this_hand_card_discard.md) | 仅向手牌自身发送的舍弃效果事件 |
| [`this_deck_card_discard`](events/this_deck_card_discard.md) | 仅向牌堆牌自身发送的舍弃效果事件 |
| [`hand_card_discarded`](events/hand_card_discarded.md) | 手牌自身舍弃效果完成后的全场通知 |
| [`deck_card_discarded`](events/deck_card_discarded.md) | 牌堆牌自身舍弃效果完成后的全场通知 |
| [`elemental_tuning_modification`](events/elemental_tuning_modification.md) | 修饰元素调和的转换结果 |
| [`elemental_tuning_completed`](events/elemental_tuning_completed.md) | 元素调和完成后的通知 |
| [`card_will_be_played`](events/card_will_be_played.md) | 手牌效果生效前的事件 |
| [`this_card_play`](events/this_card_play.md) | 执行打出的牌自身效果 |
| [`card_played`](events/card_played.md) | 打出手牌完成后的通知 |
| [`skill_will_be_used`](events/skill_will_be_used.md) | 技能效果生效前的事件 |
| [`this_skill_use`](events/this_skill_use.md) | 执行所选技能自身效果 |
| [`skill_used`](events/skill_used.md) | 技能使用完成后的通知 |
| [`this_action_replacement`](events/this_action_replacement.md) | 附属代替玩家执行一次行动 |

## 伤害、治疗与元素

| | |
| --- | --- |
| [`relative_character_target`](events/relative_character_target.md) | 按出战位置的有符号偏移定位角色 |
| [`damage_preparation`](events/damage_preparation.md) | 伤害来源、目标、元素与标志的属性修饰 |
| [`damage_calculation`](events/damage_calculation.md) | 伤害计算事件 |
| [`damage_effect`](events/damage_effect.md) | 扣除生命前的伤害结算事件 |
| [`after_damage`](events/after_damage.md) | 伤害后通知，可查询其汇总的原始命中 |
| [`healing_preparation`](events/healing_preparation.md) | 修正治疗量前可取消治疗的立即事件 |
| [`healing`](events/healing.md) | 角色恢复生命前的治疗量修正事件 |
| [`healed`](events/healed.md) | 角色治疗完成后的通知 |
| [`elemental_reaction_will_occur`](events/elemental_reaction_will_occur.md) | 反应判定后修改附着结果和默认后续的内联事件 |
| [`after_elemental_reaction`](events/after_elemental_reaction.md) | 每次实际发生的元素反应完成后的通知 |

## 角色与实体

| | |
| --- | --- |
| [`active_character_changed`](events/active_character_changed.md) | 出战角色设置完成后的通知 |
| [`character_will_be_defeated`](events/character_will_be_defeated.md) | 段收尾时确认击倒前的濒死事件 |
| [`this_character_defeated`](events/this_character_defeated.md) | 击倒清理时逐个通知被移除的附属 |
| [`character_revived`](events/character_revived.md) | 已击倒角色复苏后的通知 |
| [`this_support_enter`](events/this_support_enter.md) | 新支援立即响应的自身入场事件 |
| [`support_added`](events/support_added.md) | 支援加入场上后的全场通知 |
| [`this_support_state_change`](events/this_support_state_change.md) | 支援状态修改后的自身通知 |
| [`support_state_changed`](events/support_state_changed.md) | 支援状态写入后的全场通知 |
| [`support_removed`](events/support_removed.md) | 支援移除后向其他有效实体广播的通知 |
| [`this_summon_enter`](events/this_summon_enter.md) | 新召唤物在结算时响应的自身入场事件 |
| [`this_summon_resummon`](events/this_summon_resummon.md) | 仅向已有召唤物发送的重复请求 |
| [`summoned`](events/summoned.md) | 召唤物创建或刷新后的全场通知 |
| [`summon_removed`](events/summon_removed.md) | 召唤物移除后向其他有效实体广播的通知 |
| [`combat_status_removed`](events/combat_status_removed.md) | 出战状态移除后向其他有效实体广播的通知 |
| [`attachment_added`](events/attachment_added.md) | 新建角色附属实体或装备时登记的通知 |
| [`attachment_removed`](events/attachment_removed.md) | 角色附属实体或装备移除后向其他有效实体广播的通知 |
| [`this_combat_status_regenerate`](events/this_combat_status_regenerate.md) | 仅向已有出战状态发送的重复请求 |
| [`this_combat_status_state_change`](events/this_combat_status_state_change.md) | 状态修改后的自身通知 |
| [`this_attachment_reapply`](events/this_attachment_reapply.md) | 仅向已有角色附属实体发送的重复请求 |
| [`this_attachment_state_change`](events/this_attachment_state_change.md) | 状态修改后的自身通知 |

## 标识类型别名

| | |
| --- | --- |
| [`action_target_id`](events/action_target_id.md) | 行动目标标识、目标列表及有效目标数 |
| [`damage_source_id`](events/damage_source_id.md) | 伤害的来源标识 |
| [`character_target`](events/character_target.md) | 动态伤害和治疗的具体或相对目标 |
| [`effect_source_id`](events/effect_source_id.md) | 治疗等效果的来源标识 |
| [`element_application_source_id`](events/element_application_source_id.md) | 元素附着的来源标识 |

## 调试

| | |
| --- | --- |

## 特技

| | |
| --- | --- |
| [`cost_of_technique`](events/cost_of_technique.md) | 特技报价 |
| [`technique_will_be_used`](events/technique_will_be_used.md) | 特技使用前广播 |
| [`this_technique_use`](events/this_technique_use.md) | 特技自身效果 |
| [`technique_used`](events/technique_used.md) | 特技使用后广播 |

## 治疗种类

| 名称 | 说明 |
| --- | --- |
| [`healing_kind`](events/healing_kind.md) | 普通治疗、免于击倒恢复、复苏、生命分配和增加生命上限附带的治疗 |
