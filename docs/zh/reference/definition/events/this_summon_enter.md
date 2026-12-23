[givm](../../../reference.md) / [定义](../../definition.md) / [事件](../events.md) / **this_summon_enter**

# givm::this_summon_enter

定义于头文件 `<givm/definition.hpp>`

```cpp
struct this_summon_enter
{
    static constexpr event_category category = event_category::normal;
};
```

新召唤物的自身入场效果。[`summon`](../commands/summon.md) 或 [`add_summon`](../commands/add_summon.md) 成功创建召唤物时，先在混合队列中登记本事件，再登记 [`summoned`](summoned.md)。

结算到本事件时，仅通知新召唤物。若它已离场，则跳过自身响应。响应可通过 `context.entity()` 读取召唤物，并在独立结算域内完成效果。

[`this_summon_resummon`](this_summon_resummon.md) 刷新已有召唤物时不触发自身入场效果。
