[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **modify_support_state_input**

# givm::modify_support_state_input

定义于头文件 `<givm/definition.hpp>`

[modify_support_state](../commands/modify_support_state.md) 的动态输入，指定要修改的支援以及本次变化。

```cpp
struct modify_support_state_input
{
    support_id support;
    std::int64_t count{};
    std::int64_t round_usages{};
};
```

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `support` | `support_id` | 要修改的有效实体 |
| `count` | `std::int64_t` | 对同名状态字段的增量，默认零 |
| `round_usages` | `std::int64_t` | 对同名状态字段的增量，默认零 |

增量作用于命令实际执行时的当前值。饱和规则由 [modify_support_state](../commands/modify_support_state.md) 的 `ignore_limit` 选项决定。普通模式也会保留原有的超限部分。
