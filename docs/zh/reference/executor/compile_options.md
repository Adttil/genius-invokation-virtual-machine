[givm](../../reference.md) / [执行](../executor.md) / **compile_options**

# givm::compile_options

定义于头文件 `<givm/compile.hpp>`

一次编译为整场对局选定的规则。可以用同一批定义分别编译使用不同结算顺序的定义库，也可以只调整观察现场，保留相同的结算顺序。

```cpp
struct compile_options
{
    compile_mode mode;
    std::span<const std::string_view> public_tags{};
    reaction_ownership reaction_owner = reaction_ownership::opponent_of_target;
    settlement_fn settlement = official_settlement;
};
```

## 成员对象

| 名称 | 说明 |
| --- | --- |
| [`mode`](compile_mode.md) | 指定普通推进或额外报告观察现场 |
| `public_tags` | 允许通过 [`definition_library::public_tags`](definition_library/public_tags.md) 读取的标签名。默认为空 |
| [`reaction_owner`](reaction_ownership.md) | 伤害和直接附着发生反应时使用哪一方的反应定义表 |
| [`settlement`](settlement_fn.md) | 在每个结算点整理记录的函数。默认使用 `official_settlement`，也可传入其他内置函数或自定义函数 |

[`compile`](compile.md) 检查两个枚举的取值以及 `settlement` 是否非空。失败时返回 [`invalid_compile_option`](invalid_compile_option.md) 诊断。标签名的字符存储和整理函数须在定义库及其副本使用期间有效。
