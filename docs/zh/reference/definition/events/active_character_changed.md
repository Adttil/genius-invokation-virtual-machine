[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **active_character_changed**

# givm::active_character_changed

定义于头文件 `<givm/definition.hpp>`

```cpp
struct active_character_changed;
```

出战角色设置完成后的通知。一次结算可能存在多次切换，事件保留切换发生时的两个角色。

重复设置当前出战角色不产生本通知；首次设置出战角色仍会产生通知。

响应可通过 [`table_state::resolving_defeat_switch`](../../table/table_state.md#击倒后的选人) 判断当前是否仍在处理击倒选人及其引发的效果。

## 成员对象

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `current` | `const character_id` | 本次切入的角色 |
| `previous` | `const optional_character_id` | 本次切出的角色，首次设置出战时为空 |

## 示例

```cpp
#include <print>
#include <variant>

#include <givm/givm.hpp>

int main()
{
    givm::active_character_changed event{ .current = { givm::player_id{ 1 }, 2 } };
    std::println("玩家 1 更换出战角色: {}", event.current.player_id() == givm::player_id{ 1 });
    std::println("出战角色序号: {}", event.current.index());
}
```

输出

```text
玩家 1 更换出战角色: true
出战角色序号: 2
```

## 参阅

| | |
| --- | --- |
| [`set_active_character`](../commands/set_active_character.md) | 直接设置出战角色的命令 |
