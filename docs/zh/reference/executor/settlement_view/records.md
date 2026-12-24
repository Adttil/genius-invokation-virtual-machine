[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_view](../settlement_view.md) / **records**

# givm::settlement_view::records

按登记顺序遍历本次输入的 [`settlement_record`](../settlement_record.md)。例如，可用 `for (auto record : input.records())` 依次读取记录，按 [`record.kind()`](../settlement_record/kind.md) 决定如何处理。

返回的范围支持 `size()` 和随机访问，每个元素按值返回。范围包含原始命中、登记的入手记录、普通通知和收尾等工作。整理期间可反复遍历原始输入，写入新工作后也可继续使用已有记录。输入为空时，整理函数仍可使用 [`settlement_writer`](../settlement_writer.md) 安排工作。

```cpp
auto records() const noexcept;
```
