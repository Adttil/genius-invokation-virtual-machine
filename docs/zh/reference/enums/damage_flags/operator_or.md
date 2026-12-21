[givm](../../../reference.md) / [枚举值](../../enums.md) / [damage_flags](../damage_flags.md) / **operator|**

# givm::operator|

定义于头文件 `<givm/enums/damage_flags.hpp>`

```cpp
constexpr damage_flags operator|(damage_flags lhs, damage_flags rhs) noexcept;
constexpr damage_flags operator|(damage_flags lhs, damage_flag_bits rhs) noexcept;
constexpr damage_flags operator|(damage_flag_bits lhs, damage_flag_bits rhs) noexcept;
```

组合伤害性质，得到新的集合。

## 参数

|  |  |
| --- | --- |
| `lhs` | 已有集合或一种性质 |
| `rhs` | 要合入的性质或集合 |

## 返回值

合入 `rhs` 后的新集合。

## 示例

```cpp
#include <print>

#include <givm/enums/damage_flags.hpp>

int main()
{
    const auto flags = givm::damage_flag_bits::skill_damage | givm::damage_flag_bits::normal_attack;
    const auto combined = flags | givm::damage_flag_bits::ignore_shield;
    std::println("原集合忽略护盾: {}", flags.contains(givm::damage_flag_bits::ignore_shield));
    std::println("新集合忽略护盾: {}", combined.contains(givm::damage_flag_bits::ignore_shield));
}
```

输出

```text
原集合忽略护盾: false
新集合忽略护盾: true
```
