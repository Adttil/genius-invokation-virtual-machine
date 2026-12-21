[givm](../../../reference.md) / [执行](../../executor.md) / [random_fn](../random_fn.md) / **random_fn**

# givm::random_fn::random_fn

定义于头文件 `<givm/runtime.hpp>`

```cpp
template<class TRandom>
    requires (not std::same_as<std::remove_cv_t<TRandom>, random_fn>)
        && std::invocable<TRandom&>
        && std::convertible_to<std::invoke_result_t<TRandom&>, std::uint32_t>
constexpr explicit random_fn(TRandom& random) noexcept;
```

构造一个引用调用方随机源的视图。

## 模板参数

|  |  |
| --- | --- |
| `TRandom` | 非 const、非 volatile 对象类型，左值可无参数调用，结果可隐式转换为 `std::uint32_t` |

## 参数

|  |  |
| --- | --- |
| `random` | 要使用的随机源对象，须比本次使用活得更久 |

## 返回值

（无）

## 注意

从已有的 `random_fn` 复制构造时，副本直接引用同一个底层随机源。两个视图共享随机序列，给原视图重新赋值或销毁原视图都不影响副本。底层随机源须在所有视图使用期间保持有效。

## 示例

```cpp
#include <print>
#include <cstdint>

#include <givm/givm.hpp>

int main()
{
    std::uint32_t next = 7;
    auto source = [&]() -> std::uint32_t { return next++; };
    givm::random_fn random{ source };
    givm::random_fn copy{ random };
    std::println("第一次取得的值: {}", random());
    std::println("第二次取得的值: {}", copy());
}
```

输出

```text
第一次取得的值: 7
第二次取得的值: 8
```
