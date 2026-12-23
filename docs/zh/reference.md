# Genius Invokation Virtual Machine 参考

## 公开头文件

| 头文件 | 用途 |
| --- | --- |
| `<givm/definition_source_interface.hpp>` | 使用完整的[定义源库](reference/definition/definition_source_library.md)及源准备诊断 |
| `<givm/definition_source.hpp>` | 编写[定义源](reference/definition/source_protocol.md)，登记效果并响应事件 |
| `<givm/compile.hpp>` | [编译](reference/executor/compile.md)源库与对局流程，处理编译结果和诊断 |
| `<givm/runtime.hpp>` | 使用[定义库](reference/executor/definition_library.md)、牌桌、执行器与视图推进对局 |
| `<givm/givm.hpp>` | 全部公开能力及官方基础定义 |

这些入口可以按需组合。原有 `<givm/definition.hpp>`、`<givm/executor.hpp>` 保留完整模块接口；牌桌仍可单独通过 `<givm/table.hpp>` 使用。

## [枚举值](reference/enums.md)

| | |
| --- | --- |
| [`element`](reference/enums/element.md) | 元素 |
| [`elemental_reaction`](reference/enums/elemental_reaction.md) | 元素反应 |
| [`weapon_type`](reference/enums/weapon_type.md) | 武器类型 |
| [`weapon_type_mask`](reference/enums/weapon_type_mask.md) | 允许装备的武器类别集合 |
| [`equipment_type`](reference/enums/equipment_type.md) | 装备类别 |
| [`game_result`](reference/enums/game_result.md) | 对局结果 |

## [定义](reference/definition.md)

| | |
| --- | --- |
| [`definition_source_view`](reference/definition/definition_source_view.md) | 定义源的类型擦除视图 |
| [`definition_source_library`](reference/definition/definition_source_library.md) | 定义源库 |
| [`make_definition_source_library`](reference/definition/make_definition_source_library.md) | 创建源库并批量登记定义源 |
| [`error_string`](reference/definition/error_string.md) | 将源库登记或合并诊断转换为文本 |
| [`reaction_definition_names`](reference/definition/reaction_definition_names.md) | 编译时按反应槽位指定默认反应定义名称 |
| [命令](reference/definition/commands.md) | 游戏规则的操作描述 |
| [`any_command`](reference/definition/any_command.md) | 保存任意一种核心命令 |
| [命令输入](reference/definition/command_inputs.md) | 响应提交的动态命令参数 |
| [`routine_call`](reference/definition/routine_call.md) | 挑选或延迟调用所用的例程及参数 |
| [挑选](reference/definition/commands/select.md) | 从候选例程调用中选择一项并结算 |
| [`defer_invoke`](reference/definition/defer_invoke.md) | 准备延迟效果的入口及参数 |
| [`effect_inputs`](reference/definition/effect_inputs.md) | 已准备并拥有的效果输入 |
| [事件](reference/definition/events.md) | 可响应的游戏事件 |
| [查询](reference/definition/queries.md) | 定义提供的规则信息与检查结果 |
| [历史摘要](reference/definition/history_summary.md) | 按定义依赖选择、随通知更新的对局记录 |

## [牌桌](reference/table.md)

| | |
| --- | --- |
| [`table`](reference/table/table.md) | 牌桌 |
| [`definition_id`](reference/table/definition_id.md) | 实体采用的定义身份 |
| [`linked_deck`](reference/table/linked_deck.md) | 已确定卡牌与角色定义的牌组 |
| [`player_view`](reference/table/player_view.md) | 玩家的只读视图 |
| [`hand_card_view`](reference/table/hand_card_view.md) | 手牌的只读视图 |
| [`deck_card_view`](reference/table/deck_card_view.md) | 牌库卡牌的只读视图 |
| [`character_view`](reference/table/character_view.md) | 角色的只读视图 |

## [执行](reference/executor.md)

| | |
| --- | --- |
| [`compile`](reference/executor/compile.md) | 编译定义源与对局流程 |
| [`compile_mode`](reference/executor/compile_mode.md) | 选择普通或观察模式 |
| [`definition_library`](reference/executor/definition_library.md) | 定义库 |
| [`definition_compile_result`](reference/executor/definition_compile_result.md) | 编译成功的定义库与名称映射 |
| [`executor`](reference/executor/executor.md) | 游戏对局的执行器 |
| [`execution_state`](reference/executor/execution_state.md) | 对局执行现场的种类 |
| [`execution_view`](reference/executor/execution_view.md) | 对局执行现场的视图 |
| [`random_fn`](reference/executor/random_fn.md) | 随机函数视图 |
| [`handle_context`](reference/executor/handle_context.md) | 事件响应使用的牌桌、随机源及效果提交接口 |
| [`effect_invoker`](reference/executor/effect_invoker.md) | 响应提交后续效果的调用对象 |

## [基础定义源](reference/basic_definitions.md)

随库提供的、按版本区分的原神七圣召唤定义源。目前提供默认元素反应关联实体的占位源。

## [通用工具](reference/utils.md)

| | |
| --- | --- |
| [`optional_index`](reference/utils/optional_index.md) | 可为空的索引 |
| [`type_list`](reference/utils/type_list.md) | 类型列表 |
| [`frame_stack`](reference/utils/frame_stack.md) | 帧栈 |
