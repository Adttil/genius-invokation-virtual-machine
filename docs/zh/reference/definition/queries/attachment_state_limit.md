[givm](../../../reference.md) / [定义](../../definition.md) / [查询](../queries.md) / **attachment_state_limit**

# givm::attachment_state_limit

定义于头文件 `<givm/definition.hpp>`

给出角色附属实体的默认层数上限和每回合可用次数上限。

```cpp
struct attachment_state_limit
{
    using result_t = attachment_state;
};
```

## 返回值

[attachment_state](../../table/attachment_state.md)，其中每个字段表示新建和普通状态修改所采用的默认上限，并非实体状态必须始终满足的约束。附属、直接添加、设置状态和按增量修改状态默认使用这些上限。

本查询没有参数，结果在编译定义库时保存，运行时直接读取。定义源未提供查询时，[query_default](../query_default.md) 返回 `{}`，两个字段的上限均为零。

[add_attachment](../commands/add_attachment.md)、[attach](../commands/attach.md) 省略整个 `state` 时，各字段均请求 `UINT32_MAX`，默认裁剪后得到定义上限。若命令指定 `ignore_limit = true`，则原样使用请求值。

[`transfer_attachment`](../commands/transfer_attachment.md) 请求恢复本回合可用次数时，直接采用本查询的 `round_usages`，保留 `count`。若定义将多个独立次数编码在 `round_usages` 中，这个值应为各项次数全部恢复后的编码。

[set_attachment_state](../commands/set_attachment_state.md) 和 [modify_attachment_state](../commands/modify_attachment_state.md) 可通过命令的 `ignore_limit` 选项突破此上限。普通修改不会仅因当前值已超限而将它压回上限；赋值仍允许明确要求较小的值。

上限为零的字段可由定义通过 `ignore_limit` 记录内部计数。上层可按约定默认隐藏该字段。
