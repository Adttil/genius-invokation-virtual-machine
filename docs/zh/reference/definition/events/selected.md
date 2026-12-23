[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **selected**

# givm::selected

定义于头文件 `<givm/definition.hpp>`

```cpp
struct selected
{
    static constexpr event_category category = event_category::normal;
    const player_id player;
};
```

玩家完成一次[挑选](../commands/select.md)后的全场通知。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `player` | [`const player_id`](../../table/player_id.md) | 做出选择的玩家 |

## 结算

所选[例程](this_routine_call.md)及其派生效果全部结算后，执行器才广播本事件，然后继续外层请求之后的工作。若例程又发起一次挑选，内层挑选的 `selected` 先处理。

即使支援区已满、所选效果未能添加支援，已完成的挑选仍会产生通知。候选为空时没有选择，也没有通知。通过 [`defer_routine`](../commands/defer_routine.md) 直接执行例程本身不会触发本事件。
