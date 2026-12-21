[givm](../../../reference.md) / [定义](../../definition.md) / [查询](../queries.md) / **combat_status_state_limit**

# givm::combat_status_state_limit

定义于头文件 `<givm/definition.hpp>`

给出出战状态的默认层数上限和每回合可用次数上限。

```cpp
struct combat_status_state_limit
{
    using result_t = combat_status_state;
};
```

## 返回值

[combat_status_state](../../table/combat_status_state.md)，其中每个字段表示新建和普通状态修改所采用的默认上限，并非实体状态必须始终满足的约束。生成、直接添加、设置状态和按增量修改状态默认使用这些上限。

本查询没有参数，结果在编译定义库时保存，运行时直接读取。定义源未提供查询时，[query_default](../query_default.md) 返回 `{}`，两个字段的上限均为零。

[add_combat_status](../commands/add_combat_status.md)、[generate_combat_status](../commands/generate_combat_status.md) 省略整个 `state` 时，各字段均请求 `UINT32_MAX`，默认裁剪后得到定义上限。若命令指定 `ignore_limit = true`，则原样使用请求值。

[set_combat_status_state](../commands/set_combat_status_state.md) 和 [modify_combat_status_state](../commands/modify_combat_status_state.md) 可通过命令的 `ignore_limit` 选项突破此上限。普通修改不会仅因当前值已超限而将它压回上限；赋值仍允许明确要求较小的值。

上限为零的字段可由定义通过 `ignore_limit` 记录内部计数。上层可按约定默认隐藏该字段。
