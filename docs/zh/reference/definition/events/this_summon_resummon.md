[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **this_summon_resummon**

# givm::this_summon_resummon

定义于头文件 `<givm/definition.hpp>`

[summon](../commands/summon.md) 找到已有同定义召唤物时，仅交给首个匹配实体的重复请求。响应效果结算完成后，原命令才结束。

```cpp
struct this_summon_resummon
{
    static constexpr event_category category = event_category::normal;
    const summon_state state;
    bool refreshed = false;
};
```

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `state` | `const summon_state` | 本次请求的状态。默认按定义上限裁剪，发起命令设置 `ignore_limit = true` 时保留原值 |
| `refreshed` | `bool` | 由响应者写入，表示本次请求是否刷新了当前召唤物 |

## 结算

响应者通过 `context.entity().state()` 读取原状态。需要刷新时，定义负责修改状态并设置 `event.refreshed = true`。标记本身不会改变状态，执行状态修改命令也不会自动设置标记。即使次数已满，定义仍可将本次请求计作刷新。

本次响应及按编号继续的响应全部结束后，若标记为 `true` 且原召唤物仍在场，[`summon`](../commands/summon.md) 就在调用方的混合队列中登记一次 [`summoned`](summoned.md)，其中 `refreshed` 为 `true`。

若定义改为通过 [`add_summon`](../commands/add_summon.md) 另建一个实体，保留 `refreshed = false` 即可。新实体的入场和召唤通知由该命令登记。
