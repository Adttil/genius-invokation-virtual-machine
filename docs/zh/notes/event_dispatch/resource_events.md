[开发备忘](../../notes.md) / [事件分派](../event_dispatch.md)

# 资源结算与旧费用存放方案

这里说明资源结算规则，以及旧费用方案与当前行动系统的差别。事件的基本用法和成员见[事件 reference](../../reference/definition/events.md)。

## 广播完成后统一限幅

`modify_energy` 对每个目标分别广播 `changing_energy`，让响应者调整当前目标的有符号增量。广播结束后，命令将修正后的增量应用到此时的充能，并按零和当前充能上限统一限幅。每个目标都使用原始增量开始计算。

`set_energy` 绝对赋值和行动支付都跳过 `changing_energy`。三种操作均只在充能实际改变时记录 `energy_changed`。

## 被替代的 payment 槽位方案

旧 `calculating_card_payment`、`calculating_skill_payment`、`calculating_switch_payment` 方案把 payment 放入 table：分别使用手牌、技能以及切换目标角色对应的槽位。响应通过 command 修改槽位中的费用、行动速度或 `on_pay`；后一个响应读取前一个响应执行后的最新槽位。

当前主动切人采用 `cost_of_switch` 事件计算费用，把确认行动后才需提交的效果另行保存；当前手牌、技能和角色状态中没有上述 payment/`on_pay` 槽位。旧 `calculating_*_payment` 类型及其订阅声明已删除；该历史方案不能与现有费用报价混用。

费用预览为什么不能立即消耗效果次数、提交为什么只执行选中行动对应的效果，集中在[费用预览与提交](payment_commit.md)。

## 资源事件由领域操作决定

“骰子发生变化”不自动要求每次都广播同一种资源事件。例如投骰阶段和回合开始清空骰子，并不等价于普通增减骰操作。今后补全资源操作时，应分别确定其通知规则，不能从某一条已实现的支付路径推导所有骰子变化的广播要求。
