[givm](../../reference.md) / [执行](../executor.md) / **compile_error_reason**

# givm::compile_error_reason

定义于头文件 `<givm/compile.hpp>`

```cpp
using compile_error_reason = std::variant</* 下表中的全部错误类型 */>;
```

一次编译错误的具体原因。全部错误类型直接位于同一层 variant，不再嵌套源准备或命令错误的 variant。

## 候选类型

| | |
| --- | --- |
| [`effect_command_not_allowed`](effect_command_not_allowed.md) | 效果使用了事件类别不允许的命令 |
| [`invalid_compile_option`](invalid_compile_option.md) | 编译选项无效 |
| [`source_conflict`](../definition/source_conflict.md) | 基础定义与源集合的同名冲突 |
| [`source_missing_dependency`](../definition/source_missing_dependency.md) | 定义源缺少名称依赖 |
| [`source_selection_error`](../definition/source_selection_error.md) | 选择的定义或其依赖不存在 |
| [`definition_resolution_error`](definition_resolution_error.md) | 编译上下文的硬依赖解析错误 |
| [`definition_metadata_error`](definition_metadata_error.md) | 编译上下文的元数据查询 ID 无效或越界 |
| [`history_field_empty_name`](history_field_empty_name.md) | 历史字段名称为空 |
| [`history_field_duplicate_name`](history_field_duplicate_name.md) | 历史字段名称重复 |
| [`history_field_layout_overflow`](history_field_layout_overflow.md) | 单个历史字段布局溢出 |
| [`history_storage_layout_overflow`](history_storage_layout_overflow.md) | 全部历史摘要布局溢出 |
| [`history_field_access_error`](history_field_access_error.md) | 当前阶段不能取得历史字段 |
| [`history_field_not_found`](history_field_not_found.md) | 摘要中没有指定字段 |
| [`history_field_type_mismatch`](history_field_type_mismatch.md) | 字段数值类型或数组形态不符 |
| [`fixed_effect_input_error`](fixed_effect_input_error.md) | 固定延迟效果的入口或参数不符合目标效果要求 |
| [命令](../definition/commands.md)提供的 `givm::命令名_error` | 对应命令的参数错误，与该命令的 `error_type` 别名为同一类型 |

## 注意

需要编译检查的命令各自提供错误类型；`end_segment` 等无参数流程命令不增加错误候选。可以直接用 `std::get_if<givm::set_active_character_error>(&error.reason)` 检查切人命令的错误，也可沿用 `givm::set_active_character::error_type` 别名，不需要先取得一层通用命令错误。

`fixed_effect_input_error` 的 `reason` 使用 [`effect_input_error_reason`](effect_input_error_reason.md)，在 Debug 和 Release 编译时检查固定延迟调用的入口、输入数量、类型和嵌套参数。检查直接返回诊断，不依赖运行期异常检查。

`effect_command_not_allowed` 报告立即效果中的 `end_segment` 或 `settle`，字段 `category` 为事件类别，`command` 为命令名称。该检查在所有构建模式启用。
