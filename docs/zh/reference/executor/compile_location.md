[givm](../../reference.md) / [执行](../executor.md) / **compile_location**

# givm::compile_location

定义于头文件 `<givm/compile.hpp>`

```cpp
struct compile_location;
```

编译诊断发生的位置。与当前错误无关的位置成员为空。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `stage` | [`compile_stage`](compile_stage.md) | 编译阶段 |
| `program` | [`program_kind`](program_kind.md) | 初始化程序、回合程序或定义源登记的效果，没有关联程序时为 `program_kind::null` |
| `source` | [`definition_name`](../definition/definition_name.md) | 当前定义源的类别及名称，没有关联源时为空 |
| `program_index` | [`optional_index`](../utils/optional_index.md) | 效果在当前定义源内的登记编号，从零开始。初始化和回合程序各自使用编号 0 |
| `command_index` | [`optional_index`](../utils/optional_index.md) | 程序内命令的下标，从零开始 |

## 注意

命令位置对应定义源或调用方提交的公开命令序列，不是内部指令位置。根程序没有所属定义源。
