[givm](../../../reference.md) / [定义](../../definition.md) / [命令输入](../command_inputs.md) / **increase_max_health_input**

# givm::increase_max_health_input

定义于头文件 `<givm/definition.hpp>`

```cpp
struct increase_max_health_input
{
    effect_source_id source;
    character_id target;
    std::uint32_t value;
    bool heal = true;
};
```

通过 [`handle_context::invoke`](../../executor/handle_context/invoke.md) 提交给 [`increase_max_health`](../commands/increase_max_health.md) 的动态输入。`source` 指定效果来源，`target` 指定目标，`value` 为生命上限增加量。

## 注意

`heal` 默认为 `true`，命令增加上限后会以实际增加量发起一次可取消、可修正的治疗。指定 `false` 则只增加上限。
