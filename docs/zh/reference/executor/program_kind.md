[givm](../../reference.md) / [执行](../executor.md) / **program_kind**

# givm::program_kind

定义于头文件 `<givm/compile.hpp>`

```cpp
enum class program_kind { initialization, round, effect, null };
```

编译诊断中的程序类别。

## 枚举项

| | |
| --- | --- |
| `initialization` | 对局开始时执行一次的初始化程序 |
| `round` | 每个回合执行的根程序 |
| `effect` | 定义源通过 `add_effect` 或对应的具名接口登记的普通、立即或预览效果 |
| `null` | 诊断未指向具体程序 |
