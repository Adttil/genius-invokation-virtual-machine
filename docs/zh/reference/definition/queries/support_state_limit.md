[givm](../../../reference.md) / [定义](../../definition.md) / [查询](../queries.md) / **support_state_limit**

# givm::support_state_limit

定义于头文件 `<givm/definition.hpp>`

给出支援各项状态的默认上限，例如最多保留的层数或可用次数。

```cpp
struct support_state_limit
{
    using result_t = support_state;
};
```

## 返回值

[support_state](../../table/support_state.md)，其中每个字段表示添加、设置和按增量修改支援状态时采用的默认上限。

本查询没有参数，结果在编译定义库时保存，运行时直接读取。定义源未提供查询时，[query_default](../query_default.md) 返回 `{}`，两个字段的上限均为零。

[add_support](../commands/add_support.md) 省略整个 `state` 时，各字段均请求 `UINT32_MAX`，默认裁剪后得到定义上限。若命令指定 `ignore_limit = true`，则原样使用请求值。

[set_support_state](../commands/set_support_state.md) 和 [modify_support_state](../commands/modify_support_state.md) 可通过命令的 `ignore_limit` 选项突破此上限。普通修改不会仅因当前值已超限而将它压回上限。赋值仍允许明确要求较小的值。

上限为零的字段可由定义通过 `ignore_limit` 记录内部计数。上层可按约定默认隐藏该字段。
