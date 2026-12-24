[givm](../../../reference.md) / [执行](../../executor.md) / [settlement_writer](../settlement_writer.md) / **forward**

# givm::settlement_writer::forward

保留 [`record`](../settlement_record.md) 指定的工作，沿用其原始内容和投递方式。单播仍只通知指定实体，离场仍包含自身通知和普通广播。也可以用相同方式转发延迟效果、挑选请求和独立收尾。

记录须出自本次整理，且不能是原始命中。Debug 构建中传入原始命中会抛出 `std::invalid_argument`。

原始命中需先使用 [`summarize_damage`](summarize_damage.md) 合并或准备逐击通知。转发入手记录前，若希望沿用内置规则，请检查 [`record.retained()`](../settlement_record/retained.md)。

```cpp
void forward(settlement_record record);
```
