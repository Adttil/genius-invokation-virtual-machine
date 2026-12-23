[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **add_summon**

# givm::add_summon

定义于头文件 `<givm/definition.hpp>`

直接添加一个召唤物。可用于定义希望独立保留多个同类效果，或在移除旧实体后创建新实体的情况。

```cpp
struct add_summon_error;

struct add_summon
{
    using error_type = add_summon_error;

    using input_type = add_summon_input;

    relative_player player = relative_player::self;
    optional_definition_id<givm::definition_category::summon> definition{};
    summon_state state{
        std::numeric_limits<std::uint32_t>::max(),
        std::numeric_limits<std::uint32_t>::max()
    };
    bool ignore_limit = false;
};
```

## 成员类型

| | |
| --- | --- |
| `input_type` | [`add_summon_input`](../command_inputs/add_summon_input.md)，动态模式下的输入类型 |
| [`error_type`](#编译检查) | `add_summon_error` 的别名，即本命令的编译检查错误类型 |

## 输入

- 默认构造 `add_summon{}` 使用动态模式，由 `invoke` 提交一个 [add_summon_input](../command_inputs/add_summon_input.md)。
- `definition` 非空时使用固定模式，不消费响应输入；目标范围为 `player` 指定的一方。

`player` 沿用 [relative_player](relative_player.md) 的含义，相对于当前效果的本方。动态输入明确指定目标玩家和定义，两者须合法。

## 结算

`ignore_limit` 由命令指定，对固定和动态模式均生效。默认将 `state` 的每个字段裁剪至 [summon_state_limit](../queries/summon_state_limit.md) 给出的对应上限。设为 `true` 时，直接使用请求的状态。

省略整个 `state` 时，两个字段均请求 `UINT32_MAX`。默认裁剪后得到定义上限。若启用 `ignore_limit`，两个字段都会保留 `UINT32_MAX`，请按需显式指定初值。

目标玩家的有效召唤物数量小于其当前 [`player_state::summon_limit`](../../table/player_state.md) 时，直接创建独立实体；同定义实体的存在不改变本次操作，但同样占用容量。`usages` 可以为零，创建时不执行耗尽离场。

成功创建后，依次将 [`this_summon_enter`](../events/this_summon_enter.md) 和 [`summoned`](../events/summoned.md) 登记到混合队列。结算时先处理新召唤物自身的入场效果，再广播召唤通知，其中 `refreshed` 为 `false`。

容量按命令实际执行时目标玩家的有效召唤物计数；已移除的实体和另一位玩家的召唤物不占用该玩家的容量。每位玩家的上限默认为 4。达到或超过上限时（包括上限为零），本命令不创建实体，也不移除已有召唤物或广播 [summon_removed](../events/summon_removed.md)。从 [this_summon_resummon](../events/this_summon_resummon.md) 响应中执行本命令时，也遵循相同的容量规则。

显式指定 `.state = {}` 时，两个字段均为零；部分初始化 `state` 时，省略的字段也会初始化为零。

## 编译检查

```cpp
struct add_summon_error;
```

`add_summon::error_type` 是 `givm::add_summon_error` 的别名。`add_summon_error` 是本命令的结构化编译错误，`add_summon_error::reason` 是原因枚举。[`compile`](../../executor/compile.md) 根据本次定义集合与程序种类检查以下条件，并收集相应的结构化错误。

### 错误原因

| | |
| --- | --- |
| `dynamic_input_in_root` | 初始化或回合根流程使用了动态输入模式；该模式只允许用于定义源登记的效果 |
| `invalid_player` | `player` 不是 `relative_player::self` 或 `relative_player::opponent` |
| `invalid_definition` | `definition` 的定义 ID 数值超出本次编译集合的 `summon_view` 定义数量 |

### `add_summon_error` 的成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `cause` | `reason` | 上表中的错误原因 |
| `value` | `std::uint64_t` | 出错字段的数值；定义 ID 使用其 `value()`，枚举使用其底层数值 |
| `limit` | `std::size_t` | `invalid_definition` 对应类别的定义数量，即有效 ID 数值范围的上界（不含） |

仅与当前 `cause` 对应的附加成员具有诊断含义。`dynamic_input_in_root` 不使用附加成员；动态模式不检查未使用的固定参数。
