[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **set_health_input**

# givm::set_health_input

定义于头文件 `<givm/definition.hpp>`

[`set_health`](../commands/set_health.md) 的动态输入。

```cpp
struct set_health_input
{
    character_id target;
    std::uint32_t value;
};
```

`target` 指向有效角色，`value` 为正整数。执行时仅对存活且生命值大于零的角色生效，新生命值最多为该角色的当前生命值上限。
