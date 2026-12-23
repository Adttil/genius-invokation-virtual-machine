[givm](../../reference.md) / [牌桌](../table.md) / **routine_definition_id**

# givm::routine_definition_id、givm::optional_routine_definition_id

定义于头文件 `<givm/table.hpp>`

```cpp
using routine_definition_id = definition_id<definition_category::routine>;
using optional_routine_definition_id = optional_definition_id<definition_category::routine>;
```

例程定义的 [`definition_id`](definition_id.md) 和 [`optional_definition_id`](optional_definition_id.md) 别名。[`routine_call`](../definition/routine_call.md) 用前者指定要调用的例程。后者可以表示尚未取得例程定义。

例程按调用指定的玩家执行，牌桌上没有对应的例程实体。
