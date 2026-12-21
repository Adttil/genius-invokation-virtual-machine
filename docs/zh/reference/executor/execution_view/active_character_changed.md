[givm](../../../reference.md) / [执行](../../executor.md) / [execution_view](../execution_view.md) / **execution_view<active_character_changed>**

# givm::execution_view<execution_state::active_character_changed>

定义于头文件 `<givm/runtime.hpp>`

```cpp
template<role Role>
class execution_view<execution_state::active_character_changed, Role>;
```

一名玩家设置新出战角色前的现场视图。

此时目标角色已经确定，牌桌上仍保留原出战角色。下一次推进才实际切换。需要在切出时取消的附属由定义响应切换通知并移除。

## 成员函数

| | |
| --- | --- |
| [`resume`](resume.md) | 继续至下一处输入、观察或终局现场。 |
| [`character`](active_character_changed/character.md) | 取得本次将设置为出战的角色。 |

## 参阅

| | |
| --- | --- |
| [`executor::view_in`](../executor/view_in.md) | 取得对应执行现场的视图 |
