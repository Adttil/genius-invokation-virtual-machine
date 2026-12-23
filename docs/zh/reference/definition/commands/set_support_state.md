[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **set_support_state**

# givm::set_support_state

定义于头文件 `<givm/definition.hpp>`

设置一个支援的状态。用于指定层数与本回合剩余次数。

```cpp
struct set_support_state_error;

struct set_support_state
{
    using error_type = set_support_state_error;

    using input_type = set_support_state_input;

    relative_player player = relative_player::self;
    optional_definition_id<givm::definition_category::support> definition{};
    support_state state{};
    bool ignore_limit = false;
};
```

## 成员类型

| | |
| --- | --- |
| `input_type` | [`set_support_state_input`](../command_inputs/set_support_state_input.md)，动态模式下的输入类型 |
| [`error_type`](#编译检查) | `set_support_state_error` 的别名，即本命令的编译检查错误类型 |

## 输入

- 默认构造 `set_support_state{}` 使用动态模式，由 `invoke` 提交一个 [set_support_state_input](../command_inputs/set_support_state_input.md)。
- `definition` 非空时使用固定模式，不消费响应输入；目标范围为 `player` 指定的一方。在该玩家的支援中选取首个有效、定义 ID 相同的实体；该实体必须存在。

`player` 沿用 [relative_player](relative_player.md) 的含义，相对于当前效果的本方。动态输入直接指定要操作的有效实体。

`ignore_limit` 由命令指定，对固定和动态模式均生效。

## 结算

执行时逐字段写入新状态。`ignore_limit == false` 时，每个字段的结果为 `min(requested, max(v, L))`，其中 `requested` 是要求设置的值，`v` 是当前值，`L` 是 [support_state_limit](../queries/support_state_limit.md) 对应字段的默认上限。允许保留已有的超限值，也允许明确将它设为更小的值。

`ignore_limit == true` 时直接采用提供的完整状态，不按定义上限裁剪。`state{}` 的两个字段均为零。

例如当前值为 3、定义上限为 2，普通模式设置为 3 或 4 均得到 3，设置为 2 得到 2。

命令立即写入状态，后续命令可直接读取新值。即使写入前后状态相同，也依次登记自身通知 [`this_support_state_change`](../events/this_support_state_change.md) 和全场通知 [`support_state_changed`](../events/support_state_changed.md)。两项通知均保留本次写入前后的状态。层数或本回合次数归零时是否离场由定义决定。

## 编译检查

```cpp
struct set_support_state_error;
```

`set_support_state::error_type` 是 `givm::set_support_state_error` 的别名。`set_support_state_error` 是本命令的结构化编译错误，`set_support_state_error::reason` 是原因枚举。[`compile`](../../executor/compile.md) 根据本次定义集合与程序种类检查以下条件，并收集相应的结构化错误。

### 错误原因

| | |
| --- | --- |
| `dynamic_input_in_root` | 初始化或回合根流程使用了动态输入模式；该模式只允许用于定义源登记的效果 |
| `invalid_player` | `player` 不是 `relative_player::self` 或 `relative_player::opponent` |
| `invalid_definition` | `definition` 的定义 ID 数值超出本次编译集合的 `support_view` 定义数量 |

### `set_support_state_error` 的成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `cause` | `reason` | 上表中的错误原因 |
| `value` | `std::uint64_t` | 出错字段的数值；定义 ID 使用其 `value()`，枚举使用其底层数值 |
| `limit` | `std::size_t` | `invalid_definition` 对应类别的定义数量，即有效 ID 数值范围的上界（不含） |

仅与当前 `cause` 对应的附加成员具有诊断含义。`dynamic_input_in_root` 不使用附加成员；动态模式不检查未使用的固定参数。
