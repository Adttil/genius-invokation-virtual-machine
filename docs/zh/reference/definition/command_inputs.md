[givm](../../reference.md) / [定义](../definition.md) / **命令输入**

# 命令输入

命令输入描述一次响应产生的具体效果参数。支持动态输入的命令通过成员类型 `input_type` 指定对应的 `xxx_input`；每条动态命令消费一个此类型的对象，固定模式不占输入位置。仅支持固定模式的命令没有 `input_type`。响应按命令执行顺序通过 [`handle_context::invoke`](../executor/handle_context/invoke.md) 提交。

输入对象的数量、类型和顺序由已登记的效果决定；对象中的数组长度可以运行时确定。数组内容在 `invoke` 时复制，提交后不再借用原数组。未定义 `NDEBUG` 时，提交前检查入口与输入协议，响应返回时再检查返回入口，错误以 [`effect_input_error`](../executor/effect_input_error.md) 报告。命令执行时根据当时的牌桌检查输入值与执行前提，错误以 [`command_input_error`](../executor/command_input_error.md) 报告；此前命令对资源或实体的修改会参与判断。发布构建不保留这些检查及诊断元数据，错误输入属于未定义行为。

延迟参数通过 [`defer_invoke`](defer_invoke.md) 准备，它拥有参数和数组内容。需要事先保存或运行时组合输入时，可以使用 [`pack_inputs`](pack_inputs.md)、[`concat_inputs`](concat_inputs.md)；普通 C++ 响应仍按原方式逐项提交。

调试异常用于定位定义错误，不保证命令或整次推进回滚。捕获从推进调用传播的异常后，不应在原执行现场继续推进；也不能把这些调试诊断作为上层行动输入的常规合法性检查。

包含 `<givm/definition.hpp>` 可同时取得命令及其输入类型。字段已由某个 [事件](events.md) 完整表达时，`xxx_input` 可直接是该事件的别名；是否触发广播由命令决定。其他输入使用独立结构体。

## 类

| | |
| --- | --- |
| [`return_response_input`](command_inputs/return_response_input.md) | [`return_response`](commands/return_response.md) 的动态响应编号 |
| [`defer_effect_input`](command_inputs/defer_effect_input.md) | [`defer_effect`](commands/defer_effect.md) 的目标入口及参数 |
| [`select_input`](command_inputs/select_input.md) | [`select`](commands/select.md) 的玩家、来源、候选列表和共用目标 |
| [`defer_routine_input`](command_inputs/defer_routine_input.md) | [`defer_routine`](commands/defer_routine.md) 的玩家、来源、例程调用和目标 |
| [`routine_call`](routine_call.md) | 一次例程调用的定义与参数 |
| [`effect_inputs`](effect_inputs.md) | 已准备并拥有的效果输入 |
| [`draw_cards_input`](command_inputs/draw_cards_input.md) | [`draw_cards`](commands/draw_cards.md) 的动态输入 |
| [`insert_deck_card_input`](command_inputs/insert_deck_card_input.md) | [`insert_deck_card`](commands/insert_deck_card.md) 的动态输入 |
| [`deck_card_insertion`](command_inputs/insert_deck_card_input.md) | 一张待插入的牌及其插入位置 |
| [`reroll_dice_input`](command_inputs/reroll_dice_input.md) | [`reroll_dice`](commands/reroll_dice.md) 的动态输入 |
| [`discard_hand_card_input`](command_inputs/discard_hand_card_input.md) | [`discard_hand_card`](commands/discard_hand_card.md) 的动态输入 |
| [`add_attachment_input`](command_inputs/add_attachment_input.md) | [`add_attachment`](commands/add_attachment.md) 的动态输入 |
| [`transfer_attachment_input`](command_inputs/transfer_attachment_input.md) | [`transfer_attachment`](commands/transfer_attachment.md) 的动态输入 |
| [`add_combat_status_input`](command_inputs/add_combat_status_input.md) | [`add_combat_status`](commands/add_combat_status.md) 的动态输入 |
| [`add_summon_input`](command_inputs/add_summon_input.md) | [`add_summon`](commands/add_summon.md) 的动态输入 |
| [`add_support_input`](command_inputs/add_support_input.md) | [`add_support`](commands/add_support.md) 的动态输入 |
| [`apply_element_input`](command_inputs/apply_element_input.md) | [`apply_element`](commands/apply_element.md) 的动态输入 |
| [`attach_input`](command_inputs/attach_input.md) | [`attach`](commands/attach.md) 的动态输入 |
| [`create_hand_card_input`](command_inputs/create_hand_card_input.md) | [`create_hand_card`](commands/create_hand_card.md) 的动态输入 |
| [`return_hand_card_input`](command_inputs/return_hand_card_input.md) | [`return_hand_card`](commands/return_hand_card.md) 的动态输入 |
| [`transfer_hand_card_input`](command_inputs/transfer_hand_card_input.md) | [`transfer_hand_card`](commands/transfer_hand_card.md) 的动态输入 |
| [`remove_hand_card_input`](command_inputs/remove_hand_card_input.md) | [`remove_hand_card`](commands/remove_hand_card.md) 的动态输入 |
| [`add_card_status_input`](command_inputs/add_card_status_input.md) | [`add_card_status`](commands/add_card_status.md) 的动态输入 |
| [`set_card_status_state_input`](command_inputs/set_card_status_state_input.md) | [`set_card_status_state`](commands/set_card_status_state.md) 的动态输入 |
| [`modify_card_status_state_input`](command_inputs/modify_card_status_state_input.md) | [`modify_card_status_state`](commands/modify_card_status_state.md) 的动态输入 |
| [`remove_card_status_input`](command_inputs/remove_card_status_input.md) | [`remove_card_status`](commands/remove_card_status.md) 的动态输入 |
| [`set_card_count_input`](command_inputs/set_card_count_input.md) | [`set_card_count`](commands/set_card_count.md) 的动态输入 |
| [`set_card_definition_input`](command_inputs/set_card_definition_input.md) | [`set_card_definition`](commands/set_card_definition.md) 的动态输入 |
| [`deal_damage_input`](command_inputs/deal_damage_input.md) | [`deal_damage`](commands/deal_damage.md) 的动态输入 |
| [`damage`](command_inputs/damage.md) | 动态伤害数组中的一次伤害参数 |
| [`discard_deck_cards_input`](command_inputs/discard_deck_cards_input.md) | [`discard_deck_cards`](commands/discard_deck_cards.md) 的动态输入 |
| [`generate_combat_status_input`](command_inputs/generate_combat_status_input.md) | [`generate_combat_status`](commands/generate_combat_status.md) 的动态输入 |
| [`heal_input`](command_inputs/heal_input.md) | [`heal`](commands/heal.md) 的动态输入 |
| [`modify_attachment_state_input`](command_inputs/modify_attachment_state_input.md) | [`modify_attachment_state`](commands/modify_attachment_state.md) 的动态输入 |
| [`modify_combat_status_state_input`](command_inputs/modify_combat_status_state_input.md) | [`modify_combat_status_state`](commands/modify_combat_status_state.md) 的动态输入 |
| [`modify_energy_input`](command_inputs/modify_energy_input.md) | [`modify_energy`](commands/modify_energy.md) 的动态输入 |
| [`modify_summon_state_input`](command_inputs/modify_summon_state_input.md) | [`modify_summon_state`](commands/modify_summon_state.md) 的动态输入 |
| [`modify_support_state_input`](command_inputs/modify_support_state_input.md) | [`modify_support_state`](commands/modify_support_state.md) 的动态输入 |
| [`remove_attachment_input`](command_inputs/remove_attachment_input.md) | [`remove_attachment`](commands/remove_attachment.md) 的动态输入 |
| [`remove_combat_status_input`](command_inputs/remove_combat_status_input.md) | [`remove_combat_status`](commands/remove_combat_status.md) 的动态输入 |
| [`remove_summon_input`](command_inputs/remove_summon_input.md) | [`remove_summon`](commands/remove_summon.md) 的动态输入 |
| [`trigger_end_phase_input`](command_inputs/trigger_end_phase_input.md) | [`trigger_end_phase`](commands/trigger_end_phase.md) 的动态输入 |
| [`remove_support_input`](command_inputs/remove_support_input.md) | [`remove_support`](commands/remove_support.md) 的动态输入 |
| [`transfer_support_input`](command_inputs/transfer_support_input.md) | [`transfer_support`](commands/transfer_support.md) 的动态输入 |
| [`set_attachment_state_input`](command_inputs/set_attachment_state_input.md) | [`set_attachment_state`](commands/set_attachment_state.md) 的动态输入 |
| [`set_combat_status_state_input`](command_inputs/set_combat_status_state_input.md) | [`set_combat_status_state`](commands/set_combat_status_state.md) 的动态输入 |
| [`set_energy_input`](command_inputs/set_energy_input.md) | [`set_energy`](commands/set_energy.md) 的动态输入 |
| [`set_character_element_input`](command_inputs/set_character_element_input.md) | [`set_character_element`](commands/set_character_element.md) 的动态输入 |
| [`set_health_input`](command_inputs/set_health_input.md) | [`set_health`](commands/set_health.md) 的动态输入 |
| [`set_skill_state_input`](command_inputs/set_skill_state_input.md) | [`set_skill_state`](commands/set_skill_state.md) 的动态输入 |
| [`set_skill_definition_input`](command_inputs/set_skill_definition_input.md) | [`set_skill_definition`](commands/set_skill_definition.md) 的动态输入 |
| [`set_summon_state_input`](command_inputs/set_summon_state_input.md) | [`set_summon_state`](commands/set_summon_state.md) 的动态输入 |
| [`set_summon_definition_input`](command_inputs/set_summon_definition_input.md) | [`set_summon_definition`](commands/set_summon_definition.md) 的动态输入 |
| [`set_support_state_input`](command_inputs/set_support_state_input.md) | [`set_support_state`](commands/set_support_state.md) 的动态输入 |
| [`set_support_definition_input`](command_inputs/set_support_definition_input.md) | [`set_support_definition`](commands/set_support_definition.md) 的动态输入 |
| [`summon_input`](command_inputs/summon_input.md) | [`summon`](commands/summon.md) 的动态输入 |

## 类型别名

| | |
| --- | --- |
| [`add_dice_input`](command_inputs/add_dice_input.md) | [`add_dice`](commands/add_dice.md) 的动态输入 |
| [`remove_dice_input`](command_inputs/remove_dice_input.md) | [`remove_dice`](commands/remove_dice.md) 的动态输入 |
| [`convert_dice_input`](command_inputs/convert_dice_input.md) | [`convert_dice`](commands/convert_dice.md) 的动态输入 |
| [`increase_max_health_input`](command_inputs/increase_max_health_input.md) | [`increase_max_health`](commands/increase_max_health.md) 的动态输入 |
| [`set_active_character_input`](command_inputs/set_active_character_input.md) | [`set_active_character`](commands/set_active_character.md) 的动态输入 |
| [`swap_character_positions_input`](command_inputs/swap_character_positions_input.md) | [`swap_character_positions`](commands/swap_character_positions.md) 的动态输入 |
| [`use_skill_input`](command_inputs/use_skill_input.md) | [`use_skill`](commands/use_skill.md) 的动态输入 |
| [`play_card_input`](command_inputs/play_card_input.md) | [`play_card`](commands/play_card.md) 的动态输入 |
| [`attachment_target`](commands/attachment_target.md) | 附属实体输入中的具体 ID 或装备定位 |

## 参阅

| | |
| --- | --- |
| [`defer_invoke`](defer_invoke.md) | 准备延迟效果的入口及参数 |
| [`pack_inputs`](pack_inputs.md) | 将专用输入对象打包为拥有型输入 |
| [`concat_inputs`](concat_inputs.md) | 按顺序合并已准备的输入片段 |
| [`equipment_target`](commands/attachment_target.md) | 按角色 ID 与装备类别定位的当前装备 |
| [`relative_attachment_target`](commands/attachment_target.md) | 固定命令中的附属实体定位 |
