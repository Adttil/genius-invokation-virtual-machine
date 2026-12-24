[givm](../../reference.md) / [执行](../executor.md) / **invalid_compile_option**

# givm::invalid_compile_option

定义于头文件 `<givm/compile.hpp>`

[`compile`](compile.md) 在 [`compile_stage::options`](compile_stage.md) 报告的一项 [`compile_options`](compile_options.md) 错误。

```cpp
struct invalid_compile_option
{
    enum class reason
    {
        invalid_mode, invalid_reaction_owner, null_settlement,
        invalid_simultaneous_defeat, invalid_dying_order
    };
    reason cause;
};
```

| `cause` | 原因 |
| --- | --- |
| `reason::invalid_mode` | `mode` 超出 [`compile_mode`](compile_mode.md) 的取值范围 |
| `reason::invalid_reaction_owner` | `reaction_owner` 超出 [`reaction_ownership`](reaction_ownership.md) 的取值范围 |
| `reason::null_settlement` | `settlement` 为函数空指针 |
| `reason::invalid_simultaneous_defeat` | `simultaneous_defeat` 超出 [`simultaneous_defeat_rule`](simultaneous_defeat_rule.md) 的取值范围 |
| `reason::invalid_dying_order` | `dying` 超出 [`dying_order`](dying_order.md) 的取值范围 |
