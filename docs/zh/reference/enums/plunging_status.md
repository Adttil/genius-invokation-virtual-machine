[givm](../../reference.md) / [枚举值](../enums.md) / **plunging_status**

# givm::plunging_status

定义于头文件 `<givm/enums/plunging_status.hpp>`

```cpp
enum class plunging_status : std::uint8_t { none, eligible, consuming, consumed };
```

玩家的下落攻击资格随角色切入和技能使用变化。成功切入时立即变为 `eligible`，包括开局选出战和击倒后重选。重复设置当前出战角色不改变资格。

| 值 | 含义 |
| --- | --- |
| `none` | 没有下落攻击资格 |
| `eligible` | 切入获得资格，后续普通攻击可视为下落攻击 |
| `consuming` | 本次角色技能正在使用切入获得的资格 |
| `consumed` | 本次使用已消耗资格，供技能使用后效果判断 |

角色技能使用前的响应完成后，`eligible` 变为 `consuming`，其余值变为 `none`。即使原效果被取消，本次使用仍消耗资格。技能自身的全部响应结束后，`consuming` 变为 `consumed`，原有的 `consumed` 变为 `none`。期间切人新获得的 `eligible` 保留。

[技能使用后](../definition/events/skill_used.md)的最后一个响应完成时，只清除仍为 `consumed` 的状态。[回合结束](../definition/events/round_ended.md)的响应全部完成后，双方状态均变为 `none`。出牌、特技和调整行动速度本身都不消耗资格。

参见 [using_skill_flags](../executor/definition_library/using_skill_flags.md)、[used_skill_flags](../executor/definition_library/used_skill_flags.md)。
