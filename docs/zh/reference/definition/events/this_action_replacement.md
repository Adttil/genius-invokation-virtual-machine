[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **this_action_replacement**

# givm::this_action_replacement

定义于头文件 `<givm/definition.hpp>`

```cpp
struct this_action_replacement
{
    static constexpr event_category category = event_category::normal;
    const attachment_id attachment;
    const skill_flags flags{};
    action_speed speed = action_speed::combat;
};
```

出战角色的附属可通过本事件代替玩家选择一次行动。例如准备期间结束后，附属可以直接造成伤害，也可以使角色进行一次普通攻击。

[`before_action`](before_action.md) 的全部响应结束后，先保存当前行动玩家的重击资格。出战角色未受控时，选择第一个支持本事件的有效附属，向它单播本事件。`attachment` 为该附属的标识。`speed` 决定是否交接行动权，响应可以改成快速行动。下一次选择前重新检查替代行动。

定义自行维护附属的剩余次数及移除时机。准备技能可用 `preparing_skill` 标签标识，供其他定义在附属加入时查询。需要在切出时取消的附属可以响应 [`active_character_changed`](active_character_changed.md)，根据 `previous` 判断是否移除自身。标签和行动替代能力可以分别使用。

## 技能性质和支付

`flags` 是本次替代行动开始时的[技能性质](../../executor/definition_library/using_skill_flags.md)。附属具有 `normal_attack`、`elemental_skill` 或 `elemental_burst` 分类时，直接按角色技能推进下落攻击状态。替代行动自身不支付技能费用，也不广播普通技能或特技使用通知。直接造成伤害时，由定义显式选择伤害来源和性质。

若附属需要调用已有角色技能，可省略自身的角色技能分类，在效果中使用 [`use_skill`](../commands/use_skill.md)。该技能按自身分类处理重击、下落攻击和使用前后通知，行动权仍由附属的 `speed` 决定。若调用前须先结算新的准备附属引发的效果，可用 [`defer_program`](../commands/defer_program.md) 延后执行该技能。
