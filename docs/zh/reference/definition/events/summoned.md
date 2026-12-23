[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **summoned**

# givm::summoned

定义于头文件 `<givm/definition.hpp>`

```cpp
struct summoned
{
    static constexpr event_category category = event_category::normal;
    const summon_id summon;
    const bool refreshed = false;
};
```

召唤物创建或刷新后的全场通知。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `summon` | [`const summon_id`](../../table/summon_id.md) | 新建或刷新的召唤物 |
| `refreshed` | `const bool` | 新建时为 `false`，刷新已有实体时为 `true` |

## 结算

[`summon`](../commands/summon.md) 和 [`add_summon`](../commands/add_summon.md) 成功创建召唤物时，在 [`this_summon_enter`](this_summon_enter.md) 之后登记本事件。召唤区已满导致创建失败时，两项通知都不登记。

已有同定义召唤物响应 [`this_summon_resummon`](this_summon_resummon.md) 时，只有响应结束后 `refreshed` 为 `true` 且原实体仍有效，才登记刷新通知。直接设置或修改召唤物状态不会自动登记本事件。

已登记的通知保留召唤物的原 ID。若效果要求它在广播时仍然在场，请检查 `context.table()[event.summon].is_valid()`。
