[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **this_combat_status_regenerate**

# givm::this_combat_status_regenerate

定义于头文件 `<givm/definition.hpp>`

[generate_combat_status](../commands/generate_combat_status.md) 找到已有同定义出战状态时，仅交给首个匹配实体的重复请求。响应效果结算完成后，原命令才结束。

```cpp
struct this_combat_status_regenerate
{
    static constexpr event_category category = event_category::normal;
    const combat_status_state state;
};
```

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `state` | `const combat_status_state` | 本次请求的状态。默认按定义上限裁剪，发起命令设置 `ignore_limit = true` 时保留原值 |

已有实体的状态由响应者的 `state()` 读取。响应中的状态修改命令各自决定是否忽略上限。响应可选择刷新、累加、独立添加等处理；未提供响应或返回空入口时，本次请求结束。
