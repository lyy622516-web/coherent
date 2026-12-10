# PCB规则持久化只读核查

输入：pcb_route_start02.json、pcb_preroute_check.json。两文件顶层ok=true，value.success=true。后者DRC state=failed、totalCount=418，主要为布线前未连接，不能将业务调用成功视为DRC通过。

## 路由引擎配置

- USB90 width=15.354330708661418mil，即0.39mm；gap=guard=6mil，即0.1524mm；仅顶层。
- ETH100 width=10.62992125984252mil，即0.27mm；gap=guard=6mil，即0.1524mm；仅顶层。
- POWER_INPUT宽度候选60/40/20mil，即1.524/1.016/0.508mm，neck=8mil。
- POWER_PORTS候选40/24/16mil，即1.016/0.6096/0.4064mm，neck=8mil。
- SWITCHING=40mil，neck=12mil，仅顶层。
- 因允许neck和多档宽度，不可宣称电源全程固定宽线；应复核实际最窄段、长度及载流。

## 当前永久规则

pcb_preroute_check.value.rules={config,name}，配置内单位mm。

- config.Physics.Track.copperThickness1oz.form.data['1']：minValue=0.127、defaultValue=0.254、maxValue=2.54。
- config.Physics['Differential Pair'].differentialPair.form.strokeWidthTables.data['1']同上。
- 该差分规则的diffPairSpacingTables.data['1']：minValue/defaultValue=0.1524、maxValue=0；这是现存schema值，不应自行解释为必须零间距。
- 该差分规则differentailPairLenTolerMax=0.254mm，字段实际拼写如此。
- 目前该文件不能证明USB0.39mm、Ethernet0.27mm已成为永久约束；router pairClasses只是本次布线参数。
- guard=6mil也不等于永久侧地间距规则；config内通用Track对Copper/Plane Zone为0.254mm，最终共面阻抗几何必须另查实际铜边距离。

## CLI文档确认

正确调用：lceda-pro doc api PCB_Drc getNetRules（类名与方法名分开）。三个成功查询逐次检查顶层ok=true，存证为ruleaudit_doc_*.json。初次点号语法返回ok=false/DOC_QUERY_FAILED，已纠正；未据失败结果推断API。

- getNetRules返回数组，包含netClass（成员在sub）及未入类的net。规则字段值为规则配置中的规则名字符串；null未设置、default默认。
- 类与sub成员各保存规则字段，必须同时设置，避免同步覆盖。
- API不会验证规则名存在性，写回true也可能是悬空引用。
- overwriteNetRules整体覆写所有网络规则；必须从完整原数组克隆后改指定条目，不可只传目标网络。
- overwriteCurrentRuleConfiguration应传current.config，不是整个{config,name}。

## 后续建议（本核查未执行写入）

1. 主代理读取完整getNetRules及getCurrentRuleConfiguration作备份。
2. 从真实现有模板克隆USB90、ETH100的Track和Differential Pair规则，保留其完整嵌套schema；目标defaultValue分别0.39、0.27，差分间距目标0.1524。min/max应结合焊盘扇出允许范围设定，不能把默认值误当强制精确阻抗。不要凭空创造层表键。
3. 电源创建适合各组宽度的Track规则，并明确neck允许的最小宽度；按实际支路电流和狭颈长度复核。router的widths数组并非永久Track的min/default/max直接等价。
4. 以精确网络名绑定规则，覆盖USB_UP、HUB_DN1/2/3的DP/DM；以太网包括CH_TX/RX、TXP/TXN、RXP/RXN、W_RXP_AC/W_RXN_AC，避免router通配名与永久网络名混淆。
5. 写回配置并检查业务boolean=true；再整体写回网络规则，检查boolean=true；随后读取两者，逐条验证引用规则确实存在且类/sub一致，保存PCB并重新读取复核。
6. 最后运行DRC、统计真实线宽及差分几何；重算铜后检查顶层侧地距离与底层连续参考地。持久化宽度规则本身不能证明90/100欧姆。

本次无EDA invoke、无设计更改。
