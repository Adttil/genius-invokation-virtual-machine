[givm](../../reference.md) / [定义](../definition.md) / **命令**

# 命令

命令描述对局中要完成的操作，例如抽牌、投骰、切换出战角色和造成伤害。把这些操作组合起来，可以决定开局准备、每回合流程，以及实体响应事件时产生的效果。

规则流程与事件效果只能组合核心给定集合中的命令；公开接口不支持自行定义新的命令类型。

需要编译参数检查的命令提供独立的 `givm::命令名_error` 类型，命令的 `error_type` 是该类型的别名。例如 `draw_cards::error_type` 与 `draw_cards_error` 是同一类型。错误字段及原因见各命令页面；只包含 `<givm/definition.hpp>` 即可使用这些类型及其 [`error_string`](error_string.md) 格式化函数。

对局运行时的输入值与目标、资源等执行前提另由 [`command_input_error`](../executor/command_input_error.md) 提供调试诊断。该检查发生在实际执行时，仅在未定义 `NDEBUG` 时启用，不改变命令允许的饱和、跳过或空批次语义。

[`compile`](../executor/compile.md) 根据本次定义集合与程序类别检查有效序列中的每条命令，将错误与程序、命令位置一起收集，失败时返回 [`compile_error`](../executor/compile_error.md) 列表。命令错误直接作为 `compile_error_reason` 的候选类型；无需参数检查的流程命令可以不提供 `error_type`。

这些检查使用编译期间已知的信息，不读取对局牌桌；能独立判断的多项错误会一并报告。动态模式只检查程序是否允许消费响应输入，不检查未使用的固定字段。初始化与回合程序不能消费响应输入，此限制在所有构建模式下检查。

命令是否消费响应输入，由编译时给出的具体命令值决定。每个动态命令要求响应通过 `invoke` 提交一个由其成员类型 `input_type` 指定的 [命令输入](command_inputs.md) 对象；使用固定参数的命令不占输入位置。每个已编译入口所需输入对象的数量、类型和顺序固定，对象中的数组长度可以在响应时决定。仅支持固定模式的命令没有 `input_type`。输入类型可以显式复用事件类型，但命令不借用外层响应事件。相对玩家参数以当前效果的本方为基准。命令的内部执行函数不属于公开接口；对局通过 [执行器](../executor/executor.md) 推进，并通过执行现场观察结果和提交行动输入。

`insert_deck_card{}`、`set_active_character{}`、`swap_character_positions{}`、`use_skill{}`、`play_card{}`、`trigger_end_phase{}`、`return_hand_card{}`、`transfer_hand_card{}`、`remove_hand_card{}`、`set_skill_state{}`、`set_character_element{}`、`set_energy{}`、`modify_energy{}`、`deal_damage{}`、`apply_element{}`、`heal{}`、`set_health{}`、`increase_max_health{}`、`create_hand_card{}`、`add_dice{}`、`remove_dice{}`、`convert_dice{}`、`reroll_dice{}`，以及实体生成、添加、转移、状态设置、按增量修改和移除命令默认构造时采用动态输入；也可以显式指定固定参数，具体用法见各自页面。角色附属实体的状态修改、移除和转移命令使用 [relative_attachment_target](commands/attachment_target.md) 按定义或装备类别定位；其他按定义定位的命令显式指定 `definition`。

固定效果命令使用角色位置、本方或对方身份、定义 ID，不保存对局中才分配的实体 ID。具体实体 ID 由响应在运行时通过动态输入提交。角色位置在命令执行时解析，仅使用相对于所选一方当前出战角色的有符号偏移。

[`relative_player`](commands/relative_player.md) 的 `self`、`opponent` 相对于 [`table_state::self_player`](../table/table_state.md)。响应效果执行期间本方为响应实体所属玩家；嵌套效果结束后恢复外层。根流程默认没有本方，需要使用相对效果命令时须显式设置，不能自动采用当前行动玩家。`insert_deck_card`、`enter_character`、`shuffle_deck`、`replace_cards` 等根流程命令仍使用明确的 `player_id`。

## 开局与牌堆

| | |
| --- | --- |
| [`insert_deck_card`](commands/insert_deck_card.md) | 向牌堆插入指定牌的命令 |
| [`enter_character`](commands/enter_character.md) | 角色入场命令 |
| [`shuffle_deck`](commands/shuffle_deck.md) | 洗牌命令 |
| [`set_active_character`](commands/set_active_character.md) | 按固定目标或响应输入设置出战角色 |
| [`swap_character_positions`](commands/swap_character_positions.md) | 交换同一方两名角色的位置，保留原出战角色 |
| [`select_active_character_both`](commands/select_active_character_both.md) | 双方开局出战角色的选择命令 |
| [`draw_cards`](commands/draw_cards.md) | 抽牌命令 |
| [`create_hand_card`](commands/create_hand_card.md) | 向手牌中生成一张指定牌的命令 |
| [`return_hand_card`](commands/return_hand_card.md) | 将手牌放回所属玩家的牌堆 |
| [`transfer_hand_card`](commands/transfer_hand_card.md) | 把手牌移交给另一方 |
| [`swap_hand_cards`](commands/swap_hand_cards.md) | 交换双方的全部手牌 |
| [`remove_hand_card`](commands/remove_hand_card.md) | 直接移除手牌，不触发舍弃 |
| [`add_card_status`](commands/add_card_status.md) | 给手牌或牌堆中的牌附加状态 |
| [`set_card_status_state`](commands/set_card_status_state.md) | 覆盖卡牌附属状态的数据 |
| [`modify_card_status_state`](commands/modify_card_status_state.md) | 按增量修改卡牌附属状态的层数 |
| [`remove_card_status`](commands/remove_card_status.md) | 移除指定的卡牌附属状态 |
| [`set_card_count`](commands/set_card_count.md) | 设置一张牌自身的计数 |
| [`set_card_definition`](commands/set_card_definition.md) | 原位更换手牌或牌堆中一张牌的定义 |
| [`discard_hand_card`](commands/discard_hand_card.md) | 整批舍弃手牌，再逐张处理自身效果和全场通知 |
| [`discard_deck_cards`](commands/discard_deck_cards.md) | 整批舍弃牌堆顶的牌，再逐张处理自身效果和全场通知 |
| [`replace_cards`](commands/replace_cards.md) | 单方换牌命令 |
| [`replace_cards_both`](commands/replace_cards_both.md) | 双方开局换牌命令 |

## 回合推进

| | |
| --- | --- |
| [`start_round`](commands/start_round.md) | 投骰后显式发送回合开始规则通知 |
| [`start_dice_roll_phase`](commands/start_dice_roll_phase.md) | 双方投骰阶段的处理命令 |
| [`start_battle`](commands/start_battle.md) | 首回合战斗开始的通知命令 |
| [`begin_action`](commands/begin_action.md) | 行动阶段的处理命令 |
| [`skip_action`](commands/skip_action.md) | 跳过一方的下一次行动机会 |
| [`end_round`](commands/end_round.md) | 回合结束命令 |
| [`end_game`](commands/end_game.md) | 按指定胜负结果结束对局的命令 |

## 技能、伤害与元素

| | |
| --- | --- |
| [`add_dice`](commands/add_dice.md) | 增加指定种类和数量的元素骰并通知的命令 |
| [`remove_dice`](commands/remove_dice.md) | 扣除指定种类和数量的元素骰并通知的命令 |
| [`convert_dice`](commands/convert_dice.md) | 将指定元素骰转换为等量的目标元素骰 |
| [`reroll_dice`](commands/reroll_dice.md) | 指定玩家逐次选择骰子进行重投的命令 |
| [`use_skill`](commands/use_skill.md) | 直接使用技能并通知，不支付技能费用 |
| [`play_card`](commands/play_card.md) | 从手牌自动打出一张牌，跳过费用和玩家选择 |
| [`set_skill_state`](commands/set_skill_state.md) | 技能完整状态的赋值命令 |
| [`set_skill_definition`](commands/set_skill_definition.md) | 原位更换技能的定义 |
| [`set_character_element`](commands/set_character_element.md) | 设置一名角色自身的元素 |
| [`set_energy`](commands/set_energy.md) | 角色充能的赋值命令 |
| [`modify_energy`](commands/modify_energy.md) | 按有符号增量修改单角色或多个角色充能的命令 |
| [`deal_damage`](commands/deal_damage.md) | 造成单体或范围伤害，逐次登记命中 |
| [`heal`](commands/heal.md) | 逐目标处理治疗，通知预期和实际恢复量 |
| [`set_health`](commands/set_health.md) | 直接设定生命值，不触发伤害和治疗事件 |
| [`increase_max_health`](commands/increase_max_health.md) | 增加生命上限，可附带一次治疗 |
| [`apply_element`](commands/apply_element.md) | 元素附着命令 |

## 支援、召唤物、状态与装备

| | |
| --- | --- |
| [`add_support`](commands/add_support.md) | 添加独立支援，可选择是否执行自身入场效果 |
| [`set_support_state`](commands/set_support_state.md) | 设置支援的完整状态 |
| [`set_support_definition`](commands/set_support_definition.md) | 原位更换支援的定义 |
| [`modify_support_state`](commands/modify_support_state.md) | 按增量修改支援的层数和次数 |
| [`remove_support`](commands/remove_support.md) | 移除支援并通知离场 |
| [`transfer_support`](commands/transfer_support.md) | 将支援连同当前状态移交给另一方 |
| [`summon`](commands/summon.md) | 创建召唤物，已有同定义实体时由它决定是否刷新 |
| [`add_summon`](commands/add_summon.md) | 直接添加独立召唤物 |
| [`set_summon_state`](commands/set_summon_state.md) | 设置召唤物的完整状态 |
| [`set_summon_definition`](commands/set_summon_definition.md) | 原位更换召唤物的定义 |
| [`modify_summon_state`](commands/modify_summon_state.md) | 按增量修改召唤物的状态 |
| [`remove_summon`](commands/remove_summon.md) | 移除召唤物并通知离场 |
| [`trigger_end_phase`](commands/trigger_end_phase.md) | 让指定召唤物响应一次结束阶段事件 |
| [`generate_combat_status`](commands/generate_combat_status.md) | 生成出战状态，由已有同类实体处理重复请求 |
| [`add_combat_status`](commands/add_combat_status.md) | 直接添加独立出战状态 |
| [`set_combat_status_state`](commands/set_combat_status_state.md) | 设置出战状态的完整状态 |
| [`modify_combat_status_state`](commands/modify_combat_status_state.md) | 按增量修改出战状态的层数和次数 |
| [`remove_combat_status`](commands/remove_combat_status.md) | 移除出战状态并通知离场 |
| [`attach`](commands/attach.md) | 向角色附属状态或装备，由已有同类实体处理重复请求 |
| [`add_attachment`](commands/add_attachment.md) | 直接添加独立角色附属实体 |
| [`transfer_attachment`](commands/transfer_attachment.md) | 保留状态并转移角色附属实体的命令 |
| [`set_attachment_state`](commands/set_attachment_state.md) | 设置角色附属实体的完整状态 |
| [`modify_attachment_state`](commands/modify_attachment_state.md) | 按增量修改角色附属实体的状态 |
| [`remove_attachment`](commands/remove_attachment.md) | 移除角色附属实体并通知离场 |

## 响应与后续结算

| | |
| --- | --- |
| [`return_response`](commands/return_response.md) | 返回下一响应编号或结束响应链 |
| [`end_segment`](commands/end_segment.md) | 结束当前段而不立即执行后续工作 |
| [`settle`](commands/settle.md) | 完成已登记的后续工作再继续程序，可指定[伤害汇总范围](damage_summary_scope.md) |
| [`defer_effect`](commands/defer_effect.md) | 登记稍后执行的效果及其参数 |
| [`select`](commands/select.md) | 登记一次挑选，结算时等待玩家选择一个例程调用 |
| [`defer_routine`](commands/defer_routine.md) | 登记一次例程调用，结算时直接处理 |

## 参阅

| | |
| --- | --- |
| [`any_command`](any_command.md) | 保存任意一种核心命令 |
| [`relative_player`](commands/relative_player.md) | 相对于当前效果本方的一方 |
| [`relative_character_target`](events/relative_character_target.md) | 执行时解析的角色位置 |
| [`relative_attachment_target`](commands/attachment_target.md) | 按相对角色位置与定义或装备类别定位的附属实体 |
| [`attachment_target`](commands/attachment_target.md) | 动态输入中的附属实体定位 |
| [`equipment_target`](commands/attachment_target.md) | 按角色 ID 与装备类别定位的当前装备 |
| [`character_selection`](commands/character_selection.md) | 选择定位角色、其他角色或全部角色 |
| [`action_argument`](../executor/action_argument.md) | 行动输入参数 |
