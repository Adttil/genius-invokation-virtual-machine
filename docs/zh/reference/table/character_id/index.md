[givm](../../../reference.md) / [牌桌](../../table.md) / [character_id](../character_id.md) / **index**

# givm::character_id::index

```cpp
constexpr std::uint32_t index() const noexcept;
```

取得构造角色 ID 时使用的索引。换位和插队不会改变此索引。角色在队伍中的当前位置由 [`character_state::position`](../character_state.md) 给出。
