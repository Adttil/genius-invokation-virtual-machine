[givm](../../../reference.md) / [定义](../../definition.md) / [命令](../commands.md) / **swap_hand_cards**

# givm::swap_hand_cards

定义于头文件 `<givm/definition.hpp>`

交换双方的全部手牌。

```cpp
struct swap_hand_cards {};
```

双方各自收到对方交换前的全部有效手牌，保留原有顺序、属性、计数和附属状态。交换整体完成，不逐张检查手牌上限。原手牌 ID 失效。先为当前行动方收到的牌登记 [`hand_card_added`](../events/hand_card_added.md)，再为另一方登记。不会触发抽牌或舍弃。
