# Type-C下行端口电路核查

核查日期：2026-12-08。电路建议用于原理图实施，尚未完成实物、USB合规或故障测试。

## 推荐方案

两个外部下行口各用一颗TPS25821DSSR。该芯片集成DFP CC检测、5V电源开关和VBUS放电，适合本板USB2.0；不再组合TUSB320、TPS2553、双NOR及外部分立放电电路。移相器通信口接Hub下行1，时钟口接Hub下行2。时钟现有模块仅使用供电，调试板仍保留该口数据线。

CH334F的PWREN#经一颗SN74LVC1G04DBVR反相，同时驱动两颗TPS25821的EN；每口内部独立检测Rd后供电。两颗FAULT#开漏并接Hub OVCUR#，构成GANG故障反馈，无需手动选择。

## TPS25821接线表（每口一套）

依据[TI TPS25820/21 Rev.C官方手册](https://www.ti.com/lit/ds/symlink/tps25820.pdf)，重点第3～7、14～17、23页。

|脚|名称|建议网络|
|---|---|---|
|1、2|IN|USB_5V|
|3|CHG|GND，广告Default USB电流|
|4|EN|USB_PORT_EN，100kΩ下拉GND|
|5|FAULT#|HUB_OC#，共用10kΩ上拉3V3|
|6|SINK#|不用，NC|
|7|POL#|不用，NC|
|8|REF|100kΩ、0.5%、≤100ppm/℃至GND，靠近芯片|
|9|CC1|本口连接器A5|
|10|GND|GND|
|11|CC2|本口连接器B5|
|12|OUT|本口VBUS，不与另一口OUT短接|
|裸露底板|散热地|GND|

每颗输入近端放100nF、10µF及至少120µF有效容量的bulk（候选150µF，需考虑容差）；输出近连接器用4.7µF候选，按手册保持小于10µF。大电容应在IN侧，而非冷插座VBUS输出侧。D+/D−直接经过低电容ESD器件接Hub，不经过TPS25821；A6/B6并D+，A7/B7并D−；SBU不用NC；CC不另加Rp/Rd。

**500mA为USB2默认电流广告，不是精密限流点。** TPS25821硬件过流范围约1.60～1.84A（典型1.72A），REF不能改成任意限流电阻。5V总电源、铜宽、保护和短路试验必须按这一故障电流安排。关断反向漏电规格适用于EN=0、规定电压/温度条件；不能宣称使能期间也具备全状态反灌隔离。

TPS25820同封装/引脚，额外支持VCONN；TPS25810为20脚且支持3A，当前用途无需其额外功能。

## 反相器与默认状态

依据[TI SN74LVC1G04 Rev.AF](https://www.ti.com/lit/ds/symlink/sn74lvc1g04.pdf)：DBV封装1=NC、2=A、3=GND、4=Y、5=VCC，支持Ioff。

- 5→3V3，旁路100nF；3→GND；1→NC。
- 2→CH334F PWREN#，候选100kΩ上拉3V3；4→USB_PORT_EN。
- PWREN#=0且检测到Rd才开相应VBUS；PWREN#=1时两口关闭；输入高阻默认拉高，输出/3V3未就绪时每口EN下拉保持关闭。
- 100kΩ偏置值是工程选择，需在原理图审核及上电测试验证，不是厂家指定值。逻辑真值表：EN=NOT(PWREN#)；各口VBUS开启=EN AND 本口有效Rd。

## 现有模块Rd证据

已从当前PCB焊盘网络追到对应电阻，并由SchDoc的Value参数复核为5.1kΩ：

|模块/接口|CC1支路|CC2支路|
|---|---|---|
|移相器PCB J1（USB数据口）|A5→R2.1；R2.2→GND|B5→R4.1；R4.2→GND|
|移相器PCB J2（仅供电）|A5→R3.1；R3.2→GND|B5→R5.1；R5.2→GND|
|时钟PCB J1（仅供电）|A5→R2.1；R2.2→GND|B5→R1.1；R1.2→GND|

因此模块接口设计具备TPS25821所需Rd，未发现因CC悬空必须修改模块的证据。此结论不证明这些电阻在实际样板上已装配；还需正反插供电验证。来源为移相器`phase_shifter/phase_shifter/PHASE_SHIFTER.PcbDoc`、`SHIFTER.SchDoc`及其加工PCB；时钟`时钟模块/48MHz_timer/48MHz_timer/48MHz1-4_TCXO.PcbDoc`、`POWER.SchDoc`及其加工PCB。

## 已核对但不优先采用的分立方案

[TUSB320LAI Rev.D](https://www.ti.com/lit/ds/symlink/tusb320lai.pdf)：1/2=CC1/CC2；3 PORT拉高选DFP；4 VBUS_DET在永久DFP时可NC，若连接VBUS必须串约900kΩ；5 ADDR悬空GPIO；6/7/8不用可NC；9 ID开漏低表示Sink接入；10 GND；11 EN_N可固定GND；12 VDD=3V3、100nF去耦。GPIO/DFP仅Default广告，无需I2C。ID需上拉。采用该分立方案时，EN=NOT(PWREN# OR ID#)逻辑成立；但仍需放电及故障处理。

[TPS2553 Rev.G](https://www.ti.com/lit/ds/symlink/tps2553.pdf)：订货名为TPS2553DBVR，勿误写TPS2553DDBVR。DBV脚1 IN、2 GND、3 EN高有效、4 FAULT#、5 ILIM、6 OUT；无主动QOD放电。49.9kΩ对应约520mA典型、最低约475mA，不能保证500mA负载。若硬件必须保证500mA可用，按公式并计1%电阻容差，46.4kΩ候选约506～629mA，尚需实际参数审核。其反向保护有检测延时，不能当理想二极管。该路线零件更多，当前不建议实施。

## 验证边界

- 本方案只做5V USB2数据/电源，不宣称PD、视频或3A能力。
- 各口正反插、拔出放电、两模块同时运行、一口短路/过流、上电掉电、PC断开均需实测。
- GANG模式一口故障可能同时关闭两口；需要故障独立时应改Hub控制架构，不能仅更改FAULT接线后仍宣称独立保护。
- 端机UART桥接和模块板内CH340是独立USB设备，不能合并其UART网络。
