[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **action_target_id**

# givm::action_target_id

定义于头文件 `<givm/definition.hpp>`

```cpp
using action_target_id = variant_entity_id<entity_category::null, entity_category::character, entity_category::support, entity_category::summon>;
using action_targets = std::array<action_target_id, 2>;
constexpr std::size_t action_target_count(const action_targets& targets) noexcept;
```

出牌、使用技能、使用特技和[例程调用](this_routine_call.md)共用的目标标识。没有目标时保存 `null` 空类别，其余情况分别表示角色、支援或召唤物。

`action_targets` 按选择顺序保存两个位置。`action_target_count` 返回首个空位置前的目标数，没有空位时返回 2。费用、目标检查和实际执行使用相同的槽位约定。

## 示例

```cpp
#include <print>

#include <givm/givm.hpp>

int main()
{
    givm::action_target_id target{};
    std::println("初始没有目标: {}", (not target));
    target = givm::character_id{ givm::player_id{ 1 }, 0  };
    std::println("选择角色目标: {}", target.holds<givm::entity_category::character>());
}
```

输出

```text
初始没有目标: true
选择角色目标: true
```
