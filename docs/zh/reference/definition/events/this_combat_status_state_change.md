[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **this_combat_status_state_change**

# givm::this_combat_status_state_change

定义于头文件 `<givm/definition.hpp>`

出战状态收到的自身状态修改通知。[set_combat_status_state](../commands/set_combat_status_state.md) 和 [modify_combat_status_state](../commands/modify_combat_status_state.md) 写入状态后，将通知加入混合队列。结算时仅交给原实体。若它已离场，则跳过通知。

```cpp
struct this_combat_status_state_change
{
    static constexpr event_category category = event_category::normal;
    const combat_status_state previous;
    const combat_status_state current;
};
```

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `previous` | `const combat_status_state` | 本次修改前的状态 |
| `current` | `const combat_status_state` | 本次实际写入的状态 |

`previous` 和 `current` 记录这一次写入前后的状态。响应时若要读取此刻的状态，请使用实体的 `state()`，它可能已被后续命令修改。

层数或本回合次数为零时，定义可返回移除自身的程序，也可保留实体。每回合次数重置由定义响应适当的回合事件完成。
