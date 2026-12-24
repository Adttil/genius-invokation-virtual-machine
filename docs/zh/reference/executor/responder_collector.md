[givm](../../reference.md) / [执行](../executor.md) / **responder_collector**

# givm::responder_collector

定义于头文件 `<givm/compile.hpp>`

广播开始时的候选名单。自定义[收集函数](collect_fn.md)可根据当时的牌桌和事件选定响应者，并按希望它们响应的顺序添加。只能在当前收集函数调用内使用。

```cpp
template<class TEvent>
class responder_collector;
```

## 成员函数

| 名称 | 说明 |
| --- | --- |
| [`event`](responder_collector/event.md) | 查看即将通知的事件 |
| [`table`](responder_collector/table.md) | 读取开始广播时的牌桌 |
| [`library`](responder_collector/library.md) | 查询本场使用的定义库 |
| [`add`](responder_collector/add.md) | 追加指定实体 |
| [`add_default`](responder_collector/add_default.md) | 以默认顺序追加一方或双方的响应者 |

候选名单保留收集时的定义和顺序。收集后即使发生换位或定义变更，也按原顺序调用原定义。轮到每个候选者时，按添加它时指定的[条件](response_filter.md)判断能否响应。
