[givm](../../reference.md) / [定义](../definition.md) / **定义源协议**

# 定义源协议

定义源描述一种卡牌、角色或其他实体具有什么规则。每个源都可以使用适合自己的 C++ 类型保存配置；多个对局实体共享这份定义，而生命值、可用次数等会随对局变化的状态另由牌桌保存。

源先加入 [`definition_source_library`](definition_source_library.md)，再与本场对局需要的其他源一起编译。源对象不由库拥有，应在源库使用期间保持有效；名称、标签及依赖字符串的字符存储也必须保持有效，编译后名称和标签仍由定义库使用。

可通过 [`make_definition_source_library`](make_definition_source_library.md) 创建库并一次登记多个源，也可向空库或已有库调用 [`add`](definition_source_library/add.md)。两者都通过 `expected` 返回登记结果；失败时可以读取结构化诊断，或使用 [`error_string`](error_string.md) 输出文本。

源库的完整接口可通过 `<givm/definition_source_interface.hpp>` 引入。编写具体定义源时使用 `<givm/definition_source.hpp>`，其中包含源库、命令、事件、查询以及完整的编译与响应上下文。

最终编译由 `<givm/compile.hpp>` 提供的 [`givm::compile`](../executor/compile.md) 完成。[`normal_effect`](effect.md) 表示效果入口，定义源通过 [`definition_compile_context`](../executor/definition_compile_context.md) 登记效果，通过 [`handle_context`](../executor/handle_context.md) 响应事件。需要同时编译和运行完整对局时，也可使用 `<givm/givm.hpp>`。

## 必需成员

| | |
| --- | --- |
| `static constexpr auto category = ...;` | 定义所属类别，取 [`definition_category`](../enums/definition_category.md) 中的值 |
| `name() const` | 返回同一类别内唯一的完整名称 |
| `compile(definition_compile_context&) const` | 返回这项定义的配置数据，供查询与事件响应使用 |

`compile` 的返回值不能是 `void` 或引用，须能存入 `std::any`，因此其类型须可复制构造。返回类型由源自行决定，不必命名为 `definition_type`。

## 可选的分类与依赖

下列成员均为无参 `const` 成员，返回可遍历的字符串范围，每个元素可构造 `std::string_view`。省略成员表示相应列表为空。

| | |
| --- | --- |
| `tags()` | 返回定义自身所属的分类标签 |
| `card_dependencies()` | 返回所依赖的卡牌定义名称 |
| `status_dependencies()` | 返回所依赖的卡牌状态定义名称 |
| `support_dependencies()` | 返回所依赖的支援定义名称 |
| `summon_dependencies()` | 返回所依赖的召唤物定义名称 |
| `combat_status_dependencies()` | 返回所依赖的出战状态定义名称 |
| `character_dependencies()` | 返回所依赖的角色定义名称 |
| `skill_dependencies()` | 返回所依赖的技能定义名称 |
| `attachment_dependencies()` | 返回所依赖的角色附着实体定义名称 |
| `history_summary_dependencies()` | 返回所依赖的历史摘要定义名称 |
| `reaction_dependencies()` | 返回所依赖的反应定义名称 |
| `routine_dependencies()` | 返回所依赖的[例程](#例程)定义名称 |

`*_dependencies()` 列出必须存在的定义名称，通过 [`resolve_id`](../executor/definition_compile_context/resolve_id.md) 取得其 ID。选定源时，这些依赖也进入本次编译集合；缺失依赖会使登记失败。编译中查询未声明的硬依赖会记录诊断并返回空 ID，最终 [`compile`](../executor/compile.md) 返回失败，不以验证异常中断源的编译函数。

编译期间可自由查看本次集合中的元数据，不需要为查询另行声明依赖：[`definitions<T>()`](../executor/definition_compile_context/definitions.md) 遍历指定类别，按名称使用 [`find_definition<T>()`](../executor/definition_compile_context/find_definition.md)，按已有 ID 使用 [`operator[]`](../executor/definition_compile_context/operator_at.md)。这些视图提供名称、标签、名称依赖以及是否具有响应或自定义查询的信息，不执行响应或查询函数。

[`find_tag`](../executor/definition_compile_context/find_tag.md) 查找本次集合中的标签，未知标签返回空结果；[`find_ids_by_tag`](../executor/definition_compile_context/find_ids_by_tag.md) 可用 `治疗 & !料理` 一类表达式筛选已选择的定义。上述查询都不扩充编译集合：未知的正向标签使筛选结果为空，未知的排除标签不限制结果。

登记后，名称、标签和依赖声明必须保持不变。登记、遍历和编译可以分别调用这些接口；每次返回的范围只消费一次，但多次调用须提供相同内容。

attachment 的装备类别使用 `weapon`、`artifact`、`talent`、`technique` 标签，分别表示武器、圣遗物、天赋、特技；没有这些标签时为普通附属实体。编译后的定义库通过 [`equipment_type`](../executor/definition_library/equipment_type.md) 提供这一分类。武器类型使用 `sword`、`claymore`、`polearm`、`bow`、`catalyst` 标签。同一组内的标签互斥，由定义源保证，不进行冲突检查。装备添加与替换行为见 [`add_attachment`](commands/add_attachment.md)。

附属的 `control` 标签表示控制状态，例如冻结、石化、眩晕或水泡；`control_immunity` 表示阻止施加控制附属及效果引发的切人。控制查询检查当前仍在场的附属，移除其中一个不会解除其他实体提供的控制。免控不解除已经存在的控制，也不妨碍玩家在行动选择时主动切换。具体入口见 [`is_controlled`](../executor/definition_library/is_controlled.md)、[`is_control_immune`](../executor/definition_library/is_control_immune.md) 与 [`attach`](commands/attach.md)。标签只声明分类；到期移除等行为仍由定义响应实现。

当调用方只选择部分定义时，[`compile`](../executor/compile.md) 会保留同次调用的 [`reaction_definition_names`](reaction_definition_names.md) 指定的17 个默认反应定义，并自动加入这些定义和所选定义直接或间接按名称依赖的所有定义。例如卡牌声明生成的召唤物为名称依赖后，选择该卡牌即可带入相应召唤物；单纯按标签查询不会带入未选择的定义。

使用 [`default_reaction_id(slot)`](../executor/definition_compile_context/default_reaction_id.md) 取得本场默认反应定义 ID。生成实体和角色替换反应必须声明名称依赖并按名称解析。编译接受的反应名称及其闭包须事先 `add` 到源库，不能补足登记时缺失的依赖。

## 事件响应

源可以为所属类别的只读实体 view 和可订阅事件提供以下静态函数，其中 `definition_type` 代表本源 `compile` 的实际返回类型：

```cpp
static givm::effect<TEvent::category> handle(
    const definition_type& definition, TEvent& event,
    givm::handle_context<TView, TEvent::category>& context, std::uint32_t response_index = 0);

// preview 事件的响应没有编号形参。
static givm::preview_effect handle(
    const definition_type& definition, TPreviewEvent& event,
    givm::preview_handle_context<TView>& context);
```

实体定义的 `TView` 对应所属定义类别的 [`entity_categories_of`](../enums/entity_categories_of.md) 中的实体类别。[例程](#例程)使用 `player_view`。`TEvent` 必须属于相应实体类别的 [`subscribed_events`](subscribed_events.md)。可按具体类型编写重载，也可用受约束的函数模板覆盖多个事件。普通静态源只按匹配的函数判断是否响应，没有匹配函数就不响应，已有函数的返回类型必须正确。

响应函数通过 [`context.entity()`](../executor/handle_context/entity.md) 取得响应实体，通过 `context.table()` 读取其所属牌桌，通过 [`context.library()`](../executor/handle_context/library.md) 读取配套定义库。响应可以修改事件允许调整的成员。普通和立即响应还可以调用 `context.random()` 取得随机值，并接收首次为 0 的 `response_index`。不使用编号时可省略形参名，保留 `std::uint32_t = 0`。

返回类型须为 `effect<TEvent::category>`。不需要后续效果时返回空入口（`return {};`）。需要后续操作时，先在 `compile` 中组合[核心命令](commands.md)，通过 [`add_effect<TEvent::category>`](../executor/definition_compile_context/add_effect.md) 或同类别的具名函数登记入口。无动态输入的效果可直接 `return entry;`。需要动态输入时，准备全部输入并以 `return context.invoke(entry, inputs...);` 结束响应。预览响应自动缓存效果，待操作确认后执行。

响应返回的程序执行期间，牌桌的 [`self_player`](../table/table_state.md) 表示该响应实体所属玩家，例程使用调用时指定的玩家。固定效果命令中的 [`relative_player::self`](commands/relative_player.md) 与 `opponent` 据此确定双方。嵌套响应的程序结束后恢复外层本方，费用响应延迟执行时也使用原响应实体所属玩家。`handle` 调用本身不切换本方。读取当前响应者的所属玩家时，实体定义使用 `context.entity().player().id()`，例程使用 `context.entity().id()`。

响应可通过 [`context.query(id, parameters)`](../executor/handle_context/query.md) 取得指定定义支持的查询结果。例如，减费圣遗物按需向正在报价的牌查询 [`card_equipment_target_validation`](queries/card_equipment_target_validation.md)，确认能否装备给所属角色；天赋牌用编译时解析的角色硬依赖 ID 判断适用对象。这与 `context.library().query(id, parameters)` 的查询结果相同。

[`handle_context`](../executor/handle_context.md) 由执行器按引用提供，不可复制或移动。输入按命令执行顺序提供，每个动态命令对应一个由其 `input_type` 指定的 [`xxx_input`](command_inputs.md) 对象；使用固定参数的命令不占输入位置。输入类型可以是独立结构体，也可以是字段相符事件的显式别名；是否发送事件仍由命令决定。编译后输入对象的数量、类型和顺序固定，各对象中的数组长度可以在响应时决定。例如一个 [`deal_damage_input`](command_inputs/deal_damage_input.md) 可以包含多条伤害描述，每条可以展开为多个目标。[整理规则](../executor/settlement_fn.md)决定按目标汇总还是逐击通知。响应通过 `context.invoke(entry, inputs...)` 提交全部输入；延迟输入直接使用 [`defer_invoke`](defer_invoke.md) 的返回值。Lua 等动态定义源适配器也可使用 [`pack_inputs`](pack_inputs.md)、[`concat_inputs`](concat_inputs.md) 准备 [`effect_inputs`](effect_inputs.md)，再一次提交。

一次响应至多调用一次 `invoke`，且必须立即返回其结果。调用可能使当前事件及借用的执行现场引用失效，因此必须先完成全部计算。命令输入中的数组内容在调用时复制，返回后不再借用原数组；原数组须在复制期间保持有效，不能因本次调用扩容而失效。定义源须保证输入数量、具体类型、顺序及所属定义库都与入口匹配。未定义 `NDEBUG` 时，在写入前检查入口、重复提交及输入数量、类型与顺序，数组长度不参与类型匹配。响应返回时还检查返回入口与已提交入口是否一致。未调用 `invoke` 而直接返回的非空入口按零个输入校验。检查失败时抛出 [`effect_input_error`](../executor/effect_input_error.md)。命令的值与执行前提在实际执行时检查，错误以 [`command_input_error`](../executor/command_input_error.md) 报告。发布构建不保留这些检查或对应诊断元数据，违反约定属于未定义行为。脚本适配器可在两种构建模式下使用相同的输入对象接口，不需要脚本自行生成检查信息或处理字节布局。

固定延迟命令使用 [`fixed_defer_invoke`](fixed_defer_invoke.md) 打包参数，编译时在 Debug 和 Release 均检查参数协议。它的参数描述仅供编译使用，不写入固定程序；与运行期 `invoke` 的 Debug 检查分别管理。

调试异常不提供整个响应或推进调用的回滚保证，捕获后不应在原执行现场继续推进。调用后立即返回和借用对象的生命周期仍由定义源保证。

入口是否执行以及何时执行由事件类别和触发操作决定。`normal` 响应接收编号、返回普通效果，效果返回前完成自己的尾部结算。`immediate` 响应同样接收编号，返回的立即效果不可分段或结算，其记录归入外层段。`preview` 响应不接收编号，上下文没有 `random()`；通过同样的 `invoke` 形式缓存预览效果，在确认行动后才执行。入口类别与上下文类别不匹配时 C++ 编译失败。

切换、出牌、技能与特技的费用事件属于 `preview`。报价给出具体来源及完整目标，同一行动窗口内同一操作和目标组合只计算一次，返回的标识可反复读取结果；Debug 检查报价状态，Release 不搜索去重。

可打出的牌提供 [`this_card_play`](events/this_card_play.md) 原效果响应。原效果在费用结算与反制响应完成后执行，没有后续效果时也可返回空入口。主动技能提供 [`this_skill_use`](events/this_skill_use.md) 原效果响应，未提供时不会成为行动候选；技能分类使用定义标签。主动特技由特技装备提供 [`this_technique_use`](events/this_technique_use.md) 原效果响应，未提供时不能通过行动选择主动使用。卡牌初始状态、技能与特技初始费用和目标检查采用下述查询接口。

附属通过 [`this_action_replacement`](events/this_action_replacement.md) 替代一次玩家行动。`preparing_skill` 标签单独表示该附属属于准备技能。定义负责维护次数、移除及切出时的取消效果。带有角色技能分类的附属按技能使用更新下落攻击资格。

角色定义不订阅事件，负责提供初始状态、初始技能组和分类标签。角色被动能力定义为角色持有的技能，通过相应事件响应参与[全场广播](events.md#全场广播)，不提供 `this_skill_use` 时不会成为主动技能候选。

每次事件是否实际生效，由响应函数根据事件和对局状态判断。需要按源对象配置选择响应能力时，使用下述[动态定义源](#动态定义源)协议。

## 查询

查询取得规则信息、检查结果，或修改参数中明确允许写入的状态；不返回效果入口，也不接收随机源。源可为所属类别的 [`supported_queries`](supported_queries.md) 提供以下静态函数；`definition_type` 仍是本源 `compile` 的实际返回类型，`Q` 是具体查询类型：

```cpp
static Q::result_t query(const definition_type& definition, const Q& parameters);
```

可按查询类型编写重载或受约束的函数模板，返回类型必须正好是 `Q::result_t`。查询类型除了嵌套的结果类型，还携带所需的全部参数；需要当前实体、牌桌或目标时，都通过参数对象提供。通常查询只读取参数；[`card_state_modification`](queries/card_state_modification.md) 返回 `void`，只修改显式传入的卡牌 state。

当 `std::is_empty_v<Q>` 为 `true` 时，查询结果只由编译后的定义决定。每次编译定义库时，在该项定义的 `compile` 完成后查询一次并保存结果；游戏运行期间读取已保存的结果，不再调用定义源的 `query`。查询类型须能以 `Q{}` 构造；结果不要求是 C++ 常量表达式。非空查询按每次提供的参数求值。

静态源缺少对应 `query`，或动态源的 `can_query<Q>()` 返回 `false` 时，使用通过参数相关查找（ADL）找到的 [`query_default(parameters)`](query_default.md)，返回类型同样必须是 `Q::result_t`。需要默认方法而没有匹配实现时，定义源不满足协议。当前[查询列表](queries.md)中的每种查询均有默认方法；其中卡牌、技能与特技的目标检查仅在目标数量为零时默认返回 `valid_complete`，非零数量返回 `invalid`。

卡牌初始属性由 [`card_initial_state`](queries/card_initial_state.md) 给出，牌自身的费用与是否允许调和保存在 `card_state`。卡牌附属状态通过 [`card_state_modification`](queries/card_state_modification.md) 修改这些属性；此查询接收卡牌 state 的可变引用与该附属状态的只读 state，不读取牌外的动态状态。

卡牌可通过 [`card_equipment_target_validation`](queries/card_equipment_target_validation.md) 回答能否装备给指定角色，缺省为 `false`。该查询与完整的用牌目标检查分开；用于减费时仍须保证整张牌的报价不依赖尚未确定的目标，包含支付时的消耗对象。允许重复角色并不放宽此前提，具体兼容边界见 [`cost_of_card`](events/cost_of_card.md)。

支援、召唤物、出战状态和角色附属实体分别通过 [`support_state_limit`](queries/support_state_limit.md)、[`summon_state_limit`](queries/summon_state_limit.md)、[`combat_status_state_limit`](queries/combat_status_state_limit.md)、[`attachment_state_limit`](queries/attachment_state_limit.md) 提供各状态字段的上限，并在编译定义库时缓存。缺少相应查询时，两个字段的上限均为零。

生成和直接添加命令省略整个 `state` 时，各字段均请求 `UINT32_MAX`，默认裁剪到定义上限。显式的 `.state = {}` 将各字段初始化为零。命令设置 `ignore_limit = true` 时直接采用请求值。召唤、生成出战状态和附属请求在有同定义实体时将处理后的值交给首个匹配实体的 `handle`，由它决定如何更新状态。支援直接添加独立实体。

定义可以把上限为零的字段用于内部计数，通过设置或修改状态命令的 `ignore_limit` 选项写入。上层可约定默认只显示上限非零的字段。此约定不限制 `state()` 的读取。

支援、出战状态与角色附属实体在写入状态后将自身通知加入事件队列，结算时响应。召唤物没有状态修改自身通知。`modify_summon_state` 通过 `remove_at_zero_usages` 标签处理耗尽离场，`set_summon_state` 仅写入状态。

角色初始技能通过有参查询 [`character_initial_skill`](queries/character_initial_skill.md) 按索引逐个取得，首次返回空 ID 时结束。定义源自行决定如何产生和保存这些结果，不要求使用特定容器。

查询结果若包含引用、指针或视图，所引用的数据必须在结果使用期间保持有效。空查询的结果会随定义库保存与复制，定义源须相应保证其所借用数据的生命周期。

`name`、`tags` 及其他各类别共用的分类与依赖接口仍采用各自的具名形式。

## 例程

一种操作需要供多个效果在结算时调用，或者需要作为玩家可挑选的选项时，可以定义例程。例程源声明 `static constexpr auto category = givm::definition_category::routine;`，与其他源一样提供名称和 `compile`。调用方通过 `routine_dependencies()` 声明依赖，再以 `context.resolve_id<givm::definition_category::routine>(name)` 取得定义 ID。

例程在牌桌上没有对应实体。执行器将调用指定的玩家交给例程，使用以下普通响应签名。

```cpp
static givm::normal_effect handle(
    const definition_type& definition, givm::this_routine_call& event,
    givm::handle_context<givm::player_view>& context, std::uint32_t response_index = 0);
```

通过 `context.entity().id()` 读取本次调用的玩家，通过 [`event.call`](events/this_routine_call.md) 读取例程参数。响应效果执行时，固定命令中的 `relative_player::self` 指该玩家。例程可以使用响应编号，继续处理当前调用。

[`select`](commands/select.md) 仅执行玩家选中的例程，[`defer_routine`](commands/defer_routine.md) 直接登记一次调用。两者均在结算到请求时才调用 `handle`。同一例程可以供两种命令使用。完整示例见 [`select`](commands/select.md#示例)。

## 动态定义源

[例程](#例程)的动态源使用 `can_handle<givm::entity_category::player, givm::this_routine_call>()` 表明是否响应调用，例程没有普通查询。[历史摘要](history_summary.md)采用独立的 `layout` 与只读事件 `handle`，初始化通过仅摘要订阅的 `history_summary_initialization` 响应完成。动态摘要的能力判断为 `can_handle<Event>()`。

未声明 `is_dynamic` 或声明为 `static constexpr bool is_dynamic = false;` 时，定义源按上述静态规则提供响应与查询，不调用 `can_handle` 或 `can_query`。Lua 等动态来源的适配器可以声明以下成员，按每个源对象实际提供的能力选择响应与查询：

```cpp
static constexpr bool is_dynamic = true;

template<givm::entity_category Entity, class TEvent>
bool can_handle() const;

template<class Q>
bool can_query() const;
```

动态源须为所属类别支持的每个实体 view 与事件组合完整提供 `can_handle` 和静态 `handle`，并为每种支持的查询完整提供 `can_query` 和静态 `query`。能力判断的返回类型必须是 `bool`；普通响应返回 `normal_effect`，查询返回 `Q::result_t`。即使能力判断始终返回 `false`，对应函数仍须存在且签名正确。这些要求在构造 [`definition_source_view`](definition_source_view/constructor.md) 时由 C++ 编译检查，缺失接口或返回类型错误都会导致编译错误。可以使用泛型函数覆盖这些组合，适配器所需的脚本状态、回调引用等数据由 `compile` 返回的配置保存。

| 判断结果 | 编译定义库时的行为 |
| --- | --- |
| `can_handle<Entity, TEvent>()` 为 `true` | 启用对应 `handle` |
| `can_handle<Entity, TEvent>()` 为 `false` | 不提供该响应 |
| `can_query<Q>()` 为 `true` | 使用对应 `query` |
| `can_query<Q>()` 为 `false` | 使用 `query_default` |

能力判断在任何定义的 `compile` 或历史摘要的 `layout` 开始前对具体源对象进行，不能依赖这些操作的结果。元数据查询与最终定义库使用同次编译确定的能力。返回 `false` 的分支不会调用源的对应 `handle` 或 `query`；定义源若绕过此选择直接调用声明不支持的分支，属于未定义行为，不要求该分支提供有效结果。查询选定后仍遵守空参数查询求值一次、非空参数查询按本次参数求值的规则。

游戏运行期间不再调用源对象的能力判断。定义库公开的 [`can_handle`](../executor/definition_library/can_handle.md) 查询返回本次编译确定的响应能力。

## 历史摘要

依赖过去事件的规则可以声明 `definition_category::history_summary` 类别的摘要源。摘要字段在编译定义库时确定，在 [`executor::start`](../executor/executor/start.md) 中通过初始化事件设定初值，通常先完成双方 [`load_deck`](../executor/load_deck.md)。普通实体对某次通知的全部响应及效果完成后，才更新订阅它的摘要；这些普通响应读取的摘要尚未包含本次通知，但可以包含先完成的嵌套通知。费用预览和检查不会改变摘要。

摘要无需借用场上实体，也不会因相关卡牌尚未进入手牌而遗漏记录。需要摘要的实体定义声明相应依赖，在 `compile` 中通过 `resolve_history_field<T>(summary, field)` 取得读取键，再以 `context.table()[key]` 读取。完整协议、字段类型及示例见[历史摘要](history_summary.md)。

## 示例

```cpp
#include <utility>
#include <cstdint>
#include <print>
#include <string_view>
#include <tuple>

#include <givm/basic_definitions.hpp>
#include <givm/compile.hpp>
#include <givm/definition_source.hpp>

struct passive_skill_source
{
    static constexpr auto category = givm::definition_category::skill;

    std::string_view name() const { return "重投助手"; }
    int compile(givm::definition_compile_context&) const { return 1; }

    static givm::immediate_effect handle(
        const int& extra_rerolls,
        givm::dice_roll_preparation& event,
        givm::handle_context<givm::skill_view, givm::event_category::immediate>& context, std::uint32_t = 0)
    {
        event.reroll_count[0] += extra_rerolls;
        return {};
    }
};

int main()
{
    const passive_skill_source source{};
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
    const auto id = ids.get_id<givm::definition_category::skill>("重投助手");

    std::println("响应掷骰准备: {}", library.can_handle<givm::dice_roll_preparation, givm::entity_category::skill>(id));
}
```

输出

```text
响应掷骰准备: true
```

## 公开标签

公开标签由调用方通过 [`compile_options`](../executor/compile_options.md) 的 `public_tags` 参数统一指定。定义源仅通过 `tags()` 声明自身具有哪些标签，不决定标签的可见性。编译时为公开标签优先发放连续 ID，隐藏手牌仅暴露这个标签前缀。
