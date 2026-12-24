[givm](../../reference.md) / [执行](../executor.md) / **pending_broadcast**

# givm::pending_broadcast

定义于头文件 `<givm/compile.hpp>`

[`dispatch`](settlement_writer/dispatch.md) 安排的广播。在选定响应者与实际通知之间，可以用它安排更新本次事件的历史摘要。

```cpp
template<class TEvent>
class pending_broadcast;
```

## 成员函数

| 名称 | 说明 |
| --- | --- |
| [`record_history`](pending_broadcast/record_history.md) | 在指定位置更新本次事件的历史摘要 |

该对象只在 `dispatch` 调用的中间工作函数内使用。函数返回时，`dispatch` 自动安排向候选响应者发送事件。
