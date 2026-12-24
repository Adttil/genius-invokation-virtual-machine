[givm](../../../../reference.md) / [定义](../../../definition.md) / [事件](../../events.md) / [after_damage](../after_damage.md) / **with_defeated**

# givm::after_damage::with_defeated

返回一份 `defeated` 为指定值的伤害后事件。原事件保持不变。两份事件共享同一组[逐击记录](../damage_hits_view.md)，各击的 `defeated` 仍反映实际确认的击倒。

```cpp
after_damage with_defeated(bool result) const noexcept;
```

例如，同一角色在两个段内各受到一次伤害，第二段才被击倒。自定义[整理函数](../../../executor/settlement_fn.md)可先[汇总两击](../../../executor/settlement_writer/make_after_damage_without_defeat.md)，第一段使用这份汇总，第二段使用 `event.with_defeated(true)`。该函数本身不改变牌桌，也不发送事件。
