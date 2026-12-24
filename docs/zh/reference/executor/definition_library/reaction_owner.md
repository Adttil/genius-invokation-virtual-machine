[givm](../../../reference.md) / [执行](../../executor.md) / [definition_library](../definition_library.md) / **reaction_owner**

# givm::definition_library::reaction_owner

取得本场对局应用于伤害和直接附着的[反应归属规则](../reaction_ownership.md)。单个反应槽位实际采用的定义可通过 [`reaction_view`](../../table/reaction_view.md) 查看。

```cpp
reaction_ownership reaction_owner() const noexcept;
```
