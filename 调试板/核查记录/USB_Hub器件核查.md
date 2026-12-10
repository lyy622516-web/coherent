# USB Hub 器件核查

核查日期：2026-12-08。仅作原理图输入依据，未完成选型、ERC或硬件验证。

## 已确认资料

[沁恒CH334/335数据手册V2.8（LCSC托管）](https://atta.szlcsc.com/upload/public/pdf/source/20251203/8637D32ED47CF794A9A8B48356F899BC.pdf)，重点第2～5、10～11、17～18、28～30页；[官方下载页](https://www.wch.cn/downloads/CH334DS1_PDF.html)。

CH334F为QFN24，四口USB2.0 MTT Hub，支持GANG电源控制/过流；CH334R/P缺少过流检测。V2.8不建议新设计选S/H/X/Q/L。

### CH334F全引脚映射

|脚|名称|脚|名称|脚|名称|
|---|---|---|---|---|---|
|0|GND底板|1|OVCUR#|2|NC|
|3|XO|4|XI|5|DM4|
|6|DP4|7|DM3|8|DP3|
|9|DM2|10|DP2|11|DM1|
|12|DP1|13|LED3/SCL|14|DMU|
|15|DPU|16|RESET#/CDP|17|NC|
|18|PSELF|19|V5|20|VDD33|
|21|LED4/SDA|22|LED1|23|LED2|
|24|PWREN#|||||

V5可接5V（内部LDO）或与VDD33同接外部3.3V；去耦按供电方式配置。XI/XO接12MHz晶体，内部有负载电容；免晶体功能需确认批次配置。PSELF默认高为自供电。RESET#/CDP默认悬空；低有效复位脉宽>4µs；启动外拉高可能启用CDP。PWREN#低开、OVCUR#低报错，可配CH217电源开关；外部5V不得直连PC VBUS。

## 本项目连接建议（工程判断）

- 上行DPU/DMU接PC口；下行1/2接两个模块口；下行3接板载CH341；下行4预留或禁用。
- 两个外部下行口各自限流；GANG过流意味着一个口故障可能关闭全部下行供电。如要求故障互不影响，应评估CH335F独立控制。
- 板载CH341可配置为不可移除设备；EEPROM并非枚举的必需条件，但端口禁用及定制描述符须有配置依据。

## Type-C连接依据

[Synopsys USB2.0 Type-C实现说明](https://www.synopsys.com/articles/implementing-usb-type-c.html)：D+接A6/B6，D−接A7/B7，连接器所有VBUS/GND脚分别并接；上行UFP口CC1/CC2各自5.1kΩ到地，两个CC不能互短。下行DFP需Rp、插入检测和VBUS开关；未检测到设备前不得常送5V。仅接Rp而常开5V不是完整Type-C源端实现。

[TI TUSB320 Rev.F](https://www.ti.com/lit/ds/symlink/tusb320.pdf)：可作下行CC控制候选，2.7～5V供电；PORT拉高选DFP、ADDR悬空选GPIO模式，ID开漏低表示检测到下行设备。每个Type-C下行口需独立CC检测；其允许供电信号还需与Hub PWREN#及故障保护组合。此候选未锁定，不应据此直接布线。

## 未确认事项与验证要求

- 两模块的最大/启动电流、是否自带5V、是否会反向供电；据此确定总5V功率和每口限流/反灌保护。
- 上行VBUS存在时才允许USB连接的实现；自供电Hub的复位/上拉行为须核对，不可仅依靠电源防倒灌。
- Type-C连接器完整型号、封装、插入检测及VBUS关断/放电路径；端口需正反插验证。
- Hub采用3.3V外供或内部LDO、晶体及EEPROM配置、未用第四端口的处理均待原理图定版。
- USB差分阻抗90Ω及参考地连续性需结合实际双层叠层计算；不能把等长或DRC通过当作USB眼图验证。
