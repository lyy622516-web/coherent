
from pathlib import Path
from copy import deepcopy
import json,hashlib,shutil,re
from PIL import Image,ImageDraw,ImageFont
from docx import Document
from docx.shared import Pt,Cm,RGBColor
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.text.paragraph import Paragraph
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT,WD_CELL_VERTICAL_ALIGNMENT
from docx.opc.constants import RELATIONSHIP_TYPE as RT
ROOT=Path(__file__).resolve().parents[1];TMP=ROOT/'文档核查';REF=TMP/'模板转换副本.docx';OUT=ROOT/'调试板技术方案与设计报告 待确认 20261209.docx'
contract=(TMP/'artifact.md').read_text(encoding='utf-8');assert hashlib.sha256(REF.read_bytes()).hexdigest() in contract
shutil.copy2(REF,OUT);doc=Document(OUT);orig=doc.paragraphs[:];tables=doc.tables[:];bodyproto=deepcopy(orig[47]._p);capProto=deepcopy(orig[64]._p)
net=json.loads((ROOT/'核查记录/当前完整网表.json').read_text(encoding='utf-8-sig'));parts={c['props']['Designator']:c['props'] for c in net['components'].values()};plan=json.loads((ROOT/'核查记录/完整原理图连接期望.json').read_text(encoding='utf-8'))
def replace(p,text):
 rs=p.runs
 if not rs:p.add_run(text)
 else:
  rs[0].text=text
  for r in rs[1:]:r.text=''
def runformat(r,size=None,bold=None):
 r.font.name='Times New Roman';r._element.get_or_add_rPr().get_or_add_rFonts().set(qn('w:eastAsia'),'宋体');r.font.color.rgb=RGBColor(0,0,0)
 if size:r.font.size=Pt(size)
 if bold is not None:r.bold=bold

def para(text,style='Normal',caption=False):
 el=deepcopy(capProto if caption else bodyproto)
 for child in list(el):
  if child.tag!=qn('w:pPr'):el.remove(child)
 p=Paragraph(el,doc._body);p.style=doc.styles[style];r=p.add_run(text)
 runformat(r,10.5 if caption else (15 if style=='Heading 2' else 12),style=='Heading 2')
 f=p.paragraph_format;f.line_spacing=1;f.first_line_indent=Pt(0 if caption or style!='Normal' else 24);f.left_indent=Pt(0);f.right_indent=Pt(0);f.keep_with_next=style!='Normal';f.widow_control=True
 if style=='Heading 2':f.space_before=Pt(6);f.space_after=Pt(3)
 else:f.space_before=Pt(0);f.space_after=Pt(3)
 if caption:p.alignment=WD_ALIGN_PARAGRAPH.CENTER;f.keep_with_next=True
 return el

def h(t):return ('h',t)
def b(t):return ('p',t)
def caption(t):return ('c',t)
def table_el(headers,rows,widths,source=tables[1]):
 # 延用母版表格的属性、边框与单元格样式，按本节数据列数续建。
 t=doc.add_table(rows=1,cols=len(headers));t._tbl.tblPr.getparent().replace(t._tbl.tblPr,deepcopy(source._tbl.tblPr));t.alignment=WD_TABLE_ALIGNMENT.CENTER;t.autofit=False
 for i,w in enumerate(widths):t.columns[i].width=Cm(w)
 for row_idx,values in enumerate([headers]+rows):
  row=t.rows[0]if row_idx==0 else t.add_row()
  if row_idx==0:repeat=OxmlElement('w:tblHeader');row._tr.get_or_add_trPr().append(repeat)
  for i,(cell,text)in enumerate(zip(row.cells,values)):
   cell.width=Cm(widths[i]);cp=source.rows[min(1,len(source.rows)-1)].cells[min(i,len(source.columns)-1)]._tc.tcPr
   if cp is not None:
    cell._tc.remove(cell._tc.tcPr);cell._tc.insert(0,deepcopy(cp));cell.width=Cm(widths[i])
   cell.vertical_alignment=WD_CELL_VERTICAL_ALIGNMENT.CENTER;p=cell.paragraphs[0];replace(p,str(text));p.paragraph_format.line_spacing=1;p.paragraph_format.first_line_indent=Pt(0);p.paragraph_format.left_indent=Pt(0);p.paragraph_format.right_indent=Pt(0);p.paragraph_format.space_before=Pt(0);p.paragraph_format.space_after=Pt(1)
   for r in p.runs:runformat(r,10.5,row_idx==0)
  no=OxmlElement('w:cantSplit');row._tr.get_or_add_trPr().append(no)
 return t._tbl

def fill_existing(t,headers,rows,widths,caption_first=False):
 first=deepcopy(t.rows[0]._tr)if caption_first else None
 header_proto=deepcopy(t.rows[1 if caption_first else 0]._tr)
 for tr in list(t._tbl.tr_lst):t._tbl.remove(tr)
 if first is not None:
  t._tbl.append(first);cell=t.rows[0].cells[0];cell.width=Cm(sum(widths));replace(cell.paragraphs[0],'关键器件选型（非完整采购BOM）');rh=OxmlElement('w:tblHeader');t.rows[0]._tr.get_or_add_trPr().append(rh)
 for vals in [headers]+rows:
  tr=deepcopy(header_proto);t._tbl.append(tr);row=t.rows[-1]
  # 模板表头每列独立；删除其中示例内容但保留段落/单元格格式。
  for i,cell in enumerate(row.cells):
   if i>=len(vals):continue
   p=cell.paragraphs[0];replace(p,str(vals[i]))
   for extra in cell.paragraphs[1:]:extra._element.getparent().remove(extra._element)
   cell.width=Cm(widths[i]);cell.vertical_alignment=WD_CELL_VERTICAL_ALIGNMENT.CENTER
   p.paragraph_format.line_spacing=1;p.paragraph_format.first_line_indent=Pt(0);p.paragraph_format.left_indent=Pt(0);p.paragraph_format.right_indent=Pt(0);p.paragraph_format.space_before=Pt(0);p.paragraph_format.space_after=Pt(1)
   for r in p.runs:runformat(r,10.5,vals==headers)
  no=OxmlElement('w:cantSplit');tr.get_or_add_trPr().append(no)
 t.autofit=False;t.alignment=WD_TABLE_ALIGNMENT.CENTER
 for i,w in enumerate(widths):t.columns[i].width=Cm(w)
 row=t.rows[1 if caption_first else 0];repeat=OxmlElement('w:tblHeader');row._tr.get_or_add_trPr().append(repeat)

# 母版封面位置及文字层级保留；未提供的作者/单位明确待确认。
for i,text in {3:'调试板技术方案与设计报告',8:'署名：待确认',19:'编写单位：待确认',20:'设计初稿方案汇总',21:'2026年12月9日'}.items():replace(orig[i],text)
for row,vals in zip(tables[0].rows[1:],[['0.1','待确认','汇总调试板设计初稿、接口方案及未完成检查项。','2026-12-09'],['','','',''],['','','','']]):
 for c,v in zip(row.cells,vals):replace(c.paragraphs[0],v)
# 清除目录之外的母版排版指导文字，保留目录的域结束标记和分页符。
for i in [41,42]:
 for r in orig[i].runs:
  for t in r._r.xpath('.//w:t'):t.text=''

# 黑白功能结构图，只表达实际设计连线关系，不把仅供电时钟误画成已通信设备。
im=Image.new('RGB',(1400,740),'white');dr=ImageDraw.Draw(im);font=ImageFont.truetype(r'C:\Windows\Fonts\simsun.ttc',30);small=ImageFont.truetype(r'C:\Windows\Fonts\simsun.ttc',26)
def boxx(x,y,w,hh,text):
 dr.rectangle((x,y,x+w,y+hh),outline='black',width=3);lines=text.split('\n');cy=y+hh/2-len(lines)*18
 for line in lines:
  bb=dr.textbbox((0,0),line,font=font);dr.text((x+w/2-(bb[2]-bb[0])/2,cy),line,font=font,fill='black');cy+=36

def arrow(ps,double=False,dash=False):
 for a,z in zip(ps,ps[1:]):
  if dash:
   import math
   dist=math.dist(a,z)
   for k in range(0,int(dist),18):
    u=k/dist;v=min(k+10,dist)/dist;dr.line((a[0]+(z[0]-a[0])*u,a[1]+(z[1]-a[1])*u,a[0]+(z[0]-a[0])*v,a[1]+(z[1]-a[1])*v),fill='black',width=3)
  else:dr.line([a,z],fill='black',width=3)
 def head(a,z):
  import math
  th=math.atan2(z[1]-a[1],z[0]-a[0]);dr.polygon([z,(z[0]-14*math.cos(th-.45),z[1]-14*math.sin(th-.45)),(z[0]-14*math.cos(th+.45),z[1]-14*math.sin(th+.45))],fill='black')
 head(ps[-2],ps[-1])
 if double:head(ps[1],ps[0])
boxx(35,55,270,100,'PC\nJ2 上行Type-C');boxx(410,85,280,100,'U5 CH334F\nUSB Hub');boxx(980,20,365,100,'J3 移相器\nUSB串口通信 + 供电');boxx(980,185,365,100,'J4 时钟模块\n现有模块仅取电');boxx(410,330,280,90,'U3 CH341T\n板载USB转UART');boxx(980,330,365,90,'U6 CH9120\n以太网转UART');boxx(410,535,280,90,'U4 与门合并TXD\n不提供并发仲裁');boxx(35,520,270,120,'P1 可重构端机\nUART / W5500 MDI');boxx(35,330,270,90,'J6 W5500\n独立RJ45');boxx(980,535,365,90,'J5 CH9120\n独立RJ45');arrow([(305,105),(410,105)],True);arrow([(690,110),(840,110),(840,70),(980,70)],True);arrow([(690,155),(840,155),(840,235),(980,235)],False,True);arrow([(550,185),(550,330)],True);arrow([(550,420),(550,535)]);arrow([(980,375),(820,375),(820,580),(690,580)]);arrow([(410,580),(305,580)]);arrow([(170,520),(170,420)],True);arrow([(1160,535),(1160,420)],True);dr.text((430,470),'端机TX同时接两路RX（图中省略）',font=small,fill='black');dr.text((390,675),'实线：设计信号连接；虚线：时钟口预留USB数据。供电路径见正文。',font=small,fill='black');im.save(TMP/'调试板功能架构.png')

ports=[
['1','J1','12V电源输入','输入','DC插座','待确认','12V','待确认','外部稳压电源；输入容差与保护需复核',''],
['2','J2','PC上行USB数据及VBUS检测','输入/输出','Type-C','待确认','VBUS标称5V','待确认','上行VBUS不与板载USB_5V直接并接',''],
['3','J3','移相器USB数据及5V供电','输入/输出','Type-C','待确认','标称5V','待确认','接移相器实际PCB J1通信口；默认500mA广告',''],
['4','J4','时钟模块5V供电，预留USB数据','输出/预留','Type-C','待确认','标称5V','待确认','现有时钟模块仅取电，不枚举为USB设备',''],
['5','J5','CH9120以太网链路','输入/输出','RJ45磁性口','—','按PHY配置','—','独立CH9120网口，不与W5500共用磁性器件',''],
['6','J6','端机W5500以太网链路','输入/输出','RJ45磁性口','—','按PHY配置','—','W5500在端机；MDI经排线引出',''],
['7','P1','电源、UART、MDI、SWD及控制线','混合','30pin FFC，0.5mm','待确认','12V/3.3V及MDI','待确认','1～30定义见表3-2；31/32仅固定焊脚',''],
['8','P2','主控制器SWD','输入/输出','4pin，1.25mm','待确认','3.3V逻辑','待确认','GND、SWCLK、SWDIO、_3V3',''],
['9','P3','Helper控制器SWD','输入/输出','4pin，1.25mm','待确认','3.3V逻辑','待确认','GND、GD_SWCLK、GD_SWDIO、_3V3',''],
['10','H1','UART、SPI及GPIO引出','输入/输出','12pin，2.54mm','待确认','3.3V逻辑','待确认','用于调试接线；外接电平与负载待核对','']]
fill_existing(tables[1],['端口序号','端口名称','端口定义','端口性质','端口结构','最小值','标称/正常值','最大值','备注',''],ports,[.75,1.1,3.0,1.15,1.7,1.6,1.9,1.6,3.8,.4])
# 沿用母版最后空列，将其并入备注。
for row in tables[1].rows:row.cells[8].merge(row.cells[9])

p1=next(q for q in plan if q['designator']=='P1')['nets'];desc={1:'接地',2:'接地',3:'接地',4:'12V输入',5:'12V输入',6:'12V输入',7:'12V输入',8:'Helper SWD数据',9:'Helper SWD时钟',10:'GPIO',11:'GPIO',12:'GPIO',13:'主SWD数据',14:'主SWD时钟',15:'Helper串口',16:'Helper串口',17:'SPI片选',18:'SPI发送',19:'SPI接收',20:'SPI时钟',21:'网络连接灯',22:'接地',23:'W5500接收负',24:'W5500接收正',25:'W5500发送负',26:'W5500发送正',27:'接地',28:'网络活动灯',29:'端机UART发送',30:'端机UART接收'}
ffcrows=[[str(i),p1[str(i)],desc[i],str(i+15),p1[str(i+15)],desc[i+15]]for i in range(1,16)]
ffc=table_el(['脚号','网络','用途','脚号','网络','用途'],ffcrows,[.7,2.8,5,.7,2.8,5])
# 从保存的网表属性提取核心器件，避免将建议器件当作已落图型号。
selections=[('原降压','U1','前级约4.61V'),('本地LDO','U2','输出3.3V'),('USB转UART','U3','3.3V供电'),('UART合并','U4','两输入与门'),('USB Hub','U5','四下行端口芯片'),('网口转UART','U6','32MHz晶体'),('USB降压','U7','标称5V'),('Hub LDO','U8','输出3.3V'),('下行口控制','U9/U10','CC/开关/放电'),('电源使能反相','U11','PWREN#反相'),('Type-C','J2/J3/J4','USB2.0接口'),('RJ45','J5/J6','独立磁性口'),('端机排线座','P1','30pin/0.5mm'),('SWD插座','P2/P3','4pin/1.25mm')]
bom=[]
for name,refs,val in selections:
 ds=refs.split('/');prop=parts[ds[0]];supplier=prop.get('Supplier','待确认');man=prop.get('Manufacturer','待确认');man={'WCH(沁恒)':'沁恒','TI(德州仪器)':'TI','SGMICRO(圣邦微)':'圣邦微'}.get(man,man)
 bom.append([name,refs,val,'个',prop.get('Manufacturer Part','待确认'),str(len(ds)),man,supplier,'工程属性[1]','立创料号 '+prop.get('Supplier Part','待确认')])
fill_existing(tables[2],['器件名称','器件编号','参数值','单位','完整型号','数量','生产单位','供货单位','Datasheet','备注/可替代'],bom,[1.3,1.35,1.7,.6,3.9,.6,1.5,1.1,1.4,3.55],True)

results=table_el(['检查项','已记录结果','结果性质','后续工作'],[
['原理图','8页、108器件、418个计划引脚连接；最后ERC为零违规','设计检查[1][2]','后续修改后重新执行ERC'],
['PCB布局','100×80mm、双层、4个安装孔，外围接口已布局','设计尺寸[2]','复核插拔、结构干涉及孔位'],
['PCB保存','1424条铜层直线图元、201个过孔；108个位号及12项功能文字','保存回读[2]','不以数量代表布线质量'],
['PCB连通','仍有5条GND飞线；交付快照中非GND网络无飞线','未完成项[2]','补齐地网与回流连接'],
['PCB DRC','未清零；最后合入改线后完整复跑待做','未完成项[2]','复核间距、细颈、长度、孔及丝印'],
['硬件性能','未开展USB枚举、网口、UART、负载、温升及眼图实测','无实测结论','完成设计收尾和样机后验证']],[2.1,7.1,2.8,4.9])
gndrows=[['1','77.5000','58.7000','80.5650','59.4399'],['2','30.5000','70.3000','33.8509','69.5000'],['3','55.5000','70.3000','58.8509','69.5000'],['4','72.9000','49.7000','77.0000','50.9000'],['5','77.2000','23.7000','80.5650','27.4399']]
gnd=table_el(['序号','起点X/mm','起点Y/mm','终点X/mm','终点Y/mm'],gndrows,[1.1,3.95,3.95,3.95,3.95])

sections={
44:[b('本方案面向可重构端机及其移相器、时钟模块的联合调试，采用12V输入、USB Hub、USB转UART、以太网转UART和30pin排线构成集中接口板。报告汇总2026年12月8日交付的设计初稿，明确USB端口角色、UART共用逻辑、双RJ45分工、电源架构与PCB边界。初稿已保存8页原理图和双层PCB，但仍有5条GND飞线，DRC未清零，尚未进行硬件性能验证。[1][2]'),b('关键词：调试板；USB Hub；CH341T；CH9120；W5500；Type-C；双层PCB')],
45:[b('This report summarizes the editable debugging-board draft delivered on 8 December 2026. The board combines a 12 V input, a USB hub, a USB-to-UART bridge, an Ethernet-to-UART device, and a 30-pin FFC interface for a reconfigurable terminal. Three Type-C connectors serve one PC upstream link and two module downstream ports. Separate RJ45 connectors serve CH9120 and the terminal-side W5500. The UART transmit paths are combined by an AND gate under a single-active-interface constraint. Five ground ratlines and unresolved PCB DRC items remain. Hardware communication, power, thermal, and signal-integrity performance have not been measured.'),b('Keywords: debugging board; USB hub; UART; Ethernet; Type-C; PCB')],
46:[b('任务来源为现有调试板的功能扩展与可重构端机联调需求。参考资料为RFID_Debbug_CARD目录中的原理图、PCB及PDF；电源保留原有降压加LDO架构，USB扩展和新增5V供电另行设计。用户已将最初“两层半”明确为双层PCB，并确认3个Type-C、2个独立RJ45及板边接口布局。'),b('已确认的接口功能包括：一个Type-C接PC；两个下行口分别接移相器和时钟模块；板载CH341T和CH9120共用端机UART，无跳帽、无手动选择。30pin、0.5mm排线按参考图片保留1～30脚，删除图片31脚。'),b('技术口径为12V输入、3.3V本地逻辑、标称5V下行供电及双路独立以太网物理链路。电源输入容差、外部负载范围、排线长度、USB/以太网实测性能与验收阈值未全部确定，本文不补写未提供的指标。'),b('本次工作以可继续修改的初稿交接为终点。后续布局收尾、GND补通、DRC与制造审查由用户继续完成；不得把初稿描述为已经投板或已通过功能验收。[2]')],
51:[b('本章节内容待补充。本次资料未提供国内外产品调研、竞品实测或文献综述，不能据芯片名义能力推导本调试板的先进性或行业水平。当前器件选择依据为既有参考板、用户接口要求及核查记录中的器件手册。')],
57:[h('3.1 总体架构与信号关系'),b('总体连接如图3-1。CH334F承担USB集中扩展：下行1接J3，下行2接J4，下行3接板载CH341T，下行4未用。移相器实际PCB J1接CH340G，可用于USB串口通信；现有时钟模块J1仅取电，不会枚举为USB通信设备。调试板仍为J4预留USB数据线。[1][3]'),('image',str(TMP/'调试板功能架构.png')),caption('图3-1 调试板功能架构（设计连接关系，非实测链路图）'),h('3.2 外部接口与30pin排线'),b('表3-1汇总接口角色和已确定的标称参数。“待确认”表示尚无项目级上下限；“—”表示该行不以单一数值描述。所有3.3V、5V与12V均须在样板上复核，不能作为已测值。'),caption('表3-1 外部接口与标称信号参数'),('table',tables[1]._tbl),b('P1的触点定义见表3-2。脚8统一采用GD_SWDIO网络名；原图片的拼写差异按SWD用途整理。所选FFC封装另有31/32号固定焊脚，接GND，并非新增信号触点。排线需逐网确认针1视角、接触面与线序，不能直接套用旧21pin端机连接器序号。[1][4]'),caption('表3-2 P1的1～30触点定义'),('table',ffc),h('3.3 UART免跳帽共用方案'),b('端机PF0_TX0同时送至CH341T与CH9120的RXD；两颗芯片的TXD分别送入SN74LVC1G08与门，输出接端机PF1_RX0，即PF1_RX0 = USB_UART_TX ∧ ETH_UART_TX。这样避免两个推挽发送端直接并接，也不需要跳帽或选择信号。[1][5]'),b('使用约束是一次只由一个接口发送，另一路保持UART空闲高电平。与门不提供并发仲裁；两路同时发送或未使用一路持续拉低都会影响接收。该约束适用于用户确认的正常使用方式，仍需验证芯片复位、启动与掉电阶段的输出状态。'),h('3.4 两个独立RJ45的分工'),b('J5连接CH9120；J6连接端机既有W5500。两口不共用PHY、MDI或网口变压器。W5500本体位于端机，调试板通过P1引出TXP/TXN、RXP/RXN和状态灯信号，并补齐匹配、耦合、中心抽头和RJ45外围。[1][4]'),b('W5500 RX两路串联6.8nF，RX匹配中点与RCT不直接接3.3V；TX偏置采用本地_3V3经磁珠形成W_3V3A。两口采用HR911105A磁性连接器，屏蔽节点分别处理。跨板MDI、排线阻抗与串扰仍需样机和板厂参数复核。[4][6]'),h('3.5 电源与Type-C端口控制'),b('12V输入分为两条主要稳压支路。原SY8120B1ABC按147kΩ/22kΩ反馈得到约4.609V前级，再由SGM2036-3.3YN5G/TR生成本地_3V3。前级沿用PRE_3V3网络名，但它的设定值并非3.3V，也不能用作USB 5V。'),b('新增TPS54302DDCR生成USB_5V，标称5V，总线按2A设计预算；该预算不是每口输出保证或实测结论。TLV1117LV33DCYR再从USB_5V生成HUB_3V3，避免Hub负载全部叠加原本地LDO支路。PC上行VBUS用于检测与端口保护，不与板载5V直接并接。[1][7]'),b('每个下行口使用TPS25821DSSR，集成CC检测、电源开关和VBUS放电；CH334F的PWREN#经U11反相后驱动两口使能，检测到本口有效Rd才开启相应VBUS。用户已确认下行供电随PC USB连接状态控制，未接PC USB时不要求两模块由本板下行口上电。'),b('每口为USB默认500mA电流广告；TPS25821硬件限流约1.60～1.84A，二者不能混写。两个FAULT#并到Hub过流输入，一个端口故障可能触发两口共同关断。本方案为USB2.0数据和5V供电，不包含PD、视频或3A供电承诺。[3][8]')],
88:[h('3.1 已实施的原理图组织'),b('8页原理图分别为：UART及免选择合并、USB Hub与Type-C、CH9120与网口、12V电源、30pin端机接口、USB5V与Hub电源、Type-C下行供电、W5500网口。CH341T与Hub采用12MHz晶体，CH9120采用32MHz晶体；CH9120内部VCC节点与外部3.3V输入分开，不能直接短接。[1][9]'),h('3.2 PCB实施与软件边界'),b('PCB初稿为100×80mm双层板，接口布于外围，预留4个3.2mm安装孔。USB主干采用约0.39mm、以太网主干约0.27mm线宽，密集引脚采用局部颈缩；设置地覆铜和RJ45下方平面禁布区域。估算和布线几何并不构成实际阻抗或信号完整性测量结果。'),b('工程叠层读取为约1.6mm总厚度、约35µm铜厚。实际介质、阻焊和蚀刻将影响阻抗，应以最终板厂叠层修正。现阶段不把离线长度匹配或引擎“成功”返回等同于客户端完整DRC、回流连续性或硬件性能通过。[2][10]'),b('本次未新增端机固件、PC上位机或网络配置软件。UART波特率、CH9120网络参数与应用命令应按后续固件和实际配置确定；软件版本、安装说明和完整联调记录待补充。')],
99:[b('当前仅形成PCB设计初稿，不是制造发布版本。需先补齐5条GND飞线并重跑ERC/DRC，再审查回流路径、局部细颈、焊盘附近过孔、丝印和连接器插拔空间，之后才能生成投板资料。加工单位、工艺公差、表面处理和交期尚未确定。'),b('表4-1列出工程实际使用的核心器件，数量仅统计所列位号，不代替108器件的完整采购BOM。供货信息来自工程库属性，不代表库存、价格或交期承诺；完整BOM及Datasheet链接以工程器件属性为准。[1]'),caption('表4-1 核心器件选型与数量'),('table',tables[2]._tbl),b('本次未开展机壳、支撑件或封装结构加工设计。相关机械图、物料及装配公差待补充，不以PCB安装孔预留代替完整结构验证。')],
114:[b('本节装配细则待补充。尚无本板实装照片、焊装记录、首件检验或烧录结果。完成PCB收尾后，需结合最终BOM和所选工艺编制贴装、极性检查、QFN散热焊盘及过孔处理要求。'),b('端机与调试板应共地并按同一12V系统联动供电，断电连接排线。不同稳压器的启动、掉电和反灌边界仍需验证，当前不能宣称支持任意单板断电、独立上电或带电插拔。[4]')],
120:[b('本节为后续验证范围，未执行硬件测试。具体仪器型号、量程、校准、负载、电源容差及验收阈值待确认；不能用设计预算补填实测参数。'),b('验证应覆盖：12V到各电源轨的输出与温升；USB上行与两个下行口的正反插、枚举和断开供电行为；板载CH341T和CH9120在单一路发送条件下的UART通路；两个RJ45独立链路；30pin逐网连接、SWD及GPIO。'),b('还需验证时钟模块“仅取电、不枚举”的预期，以及下行口500mA广告、实际硬限流和GANG故障反馈之间的区别。测试记录必须区分上电、稳态、拔出、过流及掉电状态。[3][8]')],
129:[b('表7-1汇总交付快照中的设计检查结果。报告整理时主PCB文件SHA-256与交付核验记录一致，因此沿用该快照状态；本表不包含实物测试结论。[2]'),caption('表7-1 初稿实施与检查状态'),('table',results),b('5条待完善飞线均为GND，坐标见表7-2，单位mm，原点为PCB左下角。飞线坐标用于继续修改时定位，不代表可以直接用任意直线跨接；需兼顾既有铜、孔、覆铜岛及回流。'),caption('表7-2 当前5条GND飞线定位'),('table',gnd)],
142:[b('本初稿已将PC USB扩展、端机USB/网口串口调试、双独立RJ45及30pin接口集中到一块双层调试板。主要电路与接口已经落图，用户可在保存工程上继续修改。方案保留原本地电源架构，并增加独立USB 5V与端口控制。'),b('剩余工作集中于GND补通、完整DRC、制造及装配审查和样机验证。现阶段不作“已可投板”“功能已通过”或“阻抗/温升达标”的结论。')],
144:[b('本节描述完成设计收尾与样机验证后的预期接线方式，不能代替当前未完成的检查。首先在断电状态核对30pin排线方向和逐网定义，连接端机与调试板，再连接符合设计要求的12V稳压电源。'),b('USB调试时，PC接J2；移相器接J3并选用移相器实际PCB的J1通信口；时钟模块接J4，当前仅取电。下行VBUS受PC USB状态和本口CC检测控制。串口调试分别选择板载CH341T或CH9120，一次只使用一路发送。'),b('以太网接线按用途选择J5或J6：J5对应CH9120网口转串口，J6对应端机W5500。两者不互换为同一串口功能。未接PC USB时，下行口不要求给移相器和时钟供电；这是用户确认的设计行为。'),b('若出现USB不枚举，应分别检查12V、本地电源、PC上行连接、驱动及CC/Rd装配；时钟模块本来不枚举，不能据此判断Hub故障。若端机串口异常，应核查另一路TXD是否保持空闲高电平。上述定位仅为设计层面提示，具体故障处理待样机记录补充。')],
146:[b('可编辑主工程为调试板.eprj3，与sch、pcb、panel子文件夹一并保存；调试板原理图.pdf用于浏览，调试板初稿工程.zip用于完整交接。核查记录中的“隔离”“候选”文件不是主工程，不应误当最终PCB。'),b('报告署名按用户要求暂写“待确认”；编写单位、制造参数、完整验收阈值、装配细则及实测结果待确认或补充。本文件只汇总既有初稿，不修改原理图或PCB。')],
150:[b('[1] 调试板主工程与保存网表：调试板.eprj3；核查记录/完整原理图连接期望.json、当前完整网表.json。用于器件、位号、引脚和网络对应。'),b('[2] 初稿交接说明.md；核查记录/draft_main_saved.json、初稿交付文件核验.json。交付快照为2026-12-08；本文整理日期为2026-12-09。'),b('[3] 用户接口/供电选择确认；核查记录/模块TypeC通信核查.md、TypeC端口电路核查.md。'),b('[4] RFID_Debbug_CARD参考板原理图、PCB及PDF；核查记录/W5500端机接口核查.md。'),('link',('[5] TI：SN74LVC1G08数据手册','https://www.ti.com/lit/ds/symlink/sn74lvc1g08.pdf')),('link',('[6] WIZnet：W5500参考原理图与硬件设计指南','https://docs.wiznet.io/Product/Chip/Ethernet/W5500/ref-schematic')),('link',('[7] TI：TPS54302数据手册；本地电源参数详见电源器件电路核查.md','https://www.ti.com/lit/ds/symlink/tps54302.pdf')),('link',('[8] TI：TPS25820/TPS25821数据手册','https://www.ti.com/lit/ds/symlink/tps25820.pdf')),b('[9] 核查记录/UART器件电路核查.md、USB_Hub器件核查.md；CH341T与CH9120手册链接见对应核查记录。'),b('[10] 核查记录/USB双层阻抗估算.md、physical_stack_readback.json。前者为假设叠层下的估算，后者为实际工程叠层读取，不构成实测。')]
}
# 章节保持母版原位与顺序，不擅自纠正重复的“三、”。
headtext={44:'中文摘要',45:'英文摘要',46:'一、任务来源及功能与技术指标要求',51:'二、技术国内外研究进展与趋势',57:'三、技术方案及工作原理',88:'三、软硬件设计与仿真',99:'四、加工方案',114:'五、装配方案',120:'六、功能与性能调试与测试方案',129:'七、测试及结果',142:'八、总结',144:'九、使用说明书',146:'十、其他说明',150:'十一、引用的技术文献清单'}
keys=list(sections)
for idx in reversed(keys):
 hp=orig[idx];nextel=orig[keys[keys.index(idx)+1]]._p if keys.index(idx)+1<len(keys)else doc._element.body.sectPr
 cur=hp._p.getnext()
 while cur is not None and cur is not nextel:
  nxt=cur.getnext();cur.getparent().remove(cur);cur=nxt
 replace(hp,headtext[idx]);anchor=hp._p
 for kind,value in sections[idx]:
  if kind in ['p','h','c']:el=para(value,'Heading 2'if kind=='h'else'Normal',kind=='c')
  elif kind=='table':el=value
  elif kind=='image':
   el=para('',caption=True);pp=Paragraph(el,doc._body);pp.add_run().add_picture(value,width=Cm(16.8));pp.paragraph_format.keep_with_next=True
  elif kind=='link':
   el=para('');pp=Paragraph(el,doc._body);pp.paragraph_format.first_line_indent=Pt(0);link=OxmlElement('w:hyperlink');link.set(qn('r:id'),doc.part.relate_to(value[1],RT.HYPERLINK,is_external=True));rr=OxmlElement('w:r');pr=OxmlElement('w:rPr');fonts=OxmlElement('w:rFonts');fonts.set(qn('w:ascii'),'Times New Roman');fonts.set(qn('w:hAnsi'),'Times New Roman');fonts.set(qn('w:eastAsia'),'宋体');pr.append(fonts);co=OxmlElement('w:color');co.set(qn('w:val'),'000000');pr.append(co);rr.append(pr);tt=OxmlElement('w:t');tt.text=value[0];rr.append(tt);link.append(rr);pp._p.append(link)
  anchor.addnext(el);anchor=el
# 按用户规范覆盖母版自带蓝/红字及行距冲突；字号保留各角色层级。
for name,size in [('Normal',12),('Heading 1',16),('Heading 2',15),('Heading 3',14)]:
 st=doc.styles[name];st.font.name='Times New Roman';st.font.size=Pt(size);st.font.color.rgb=RGBColor(0,0,0);st._element.get_or_add_rPr().get_or_add_rFonts().set(qn('w:eastAsia'),'宋体');st.paragraph_format.line_spacing=1
for st in doc.styles:
 if hasattr(st,'font') and st.font is not None:
  st.font.color.rgb=RGBColor(0,0,0)
 if st.type==1:
  st.paragraph_format.line_spacing=1
  if hasattr(st,'font') and st.font is not None:st.font.name='Times New Roman';st.font.color.rgb=RGBColor(0,0,0)
# 替换页脚中不属于本项目的旧机构使用声明，保持原页码域及其位置。
for sec in doc.sections:
 for pp in sec.footer.paragraphs:
  if 'Not for use' in pp.text:replace(pp,'调试板设计初稿汇总；后续设计及验证待完善。')
# 所有正文、表格、目录缓存、页眉页脚文字黑色；不触及母版原图形。
for part in [doc.part]+[s.header.part for s in doc.sections]+[s.footer.part for s in doc.sections]:
 for rp in part.element.xpath('.//w:rPr'):
  for k in ['w:rFonts','w:color']:
   nodes=rp.findall(qn(k))
   for node in nodes:rp.remove(node)
  fonts=OxmlElement('w:rFonts');fonts.set(qn('w:ascii'),'Times New Roman');fonts.set(qn('w:hAnsi'),'Times New Roman');fonts.set(qn('w:eastAsia'),'宋体');rp.insert(0,fonts);co=OxmlElement('w:color');co.set(qn('w:val'),'000000');rp.append(co)
 for co in part.element.xpath('.//w:color'):co.set(qn('w:val'),'000000')
 for shade in part.element.xpath('.//w:shd'):
  if shade.get(qn('w:fill'))not in [None,'auto','FFFFFF']:shade.set(qn('w:fill'),'FFFFFF')
 for pp in part.element.xpath('.//w:pPr'):
  sp=pp.find(qn('w:spacing'))
  if sp is None:sp=OxmlElement('w:spacing');pp.append(sp)
  sp.set(qn('w:line'),'240');sp.set(qn('w:lineRule'),'auto')
# 清除母版示例列表编号及字符缩进，防止复制段落导致隐式编号/窄列裁切。
for pp in doc.element.body.xpath('.//w:pPr'):
 for nn in list(pp.findall(qn('w:numPr'))):pp.remove(nn)
for st in doc.styles:
 if st.type==1:
  pr=st._element.find(qn('w:pPr'))
  if pr is not None:
   for nn in list(pr.findall(qn('w:numPr'))):pr.remove(nn)
for t in doc.tables:
 for row in t.rows:
  for cell in row.cells:
   for p in cell.paragraphs:
    pr=p._p.get_or_add_pPr()
    for nn in list(pr.findall(qn('w:ind'))):pr.remove(nn)
    ind=OxmlElement('w:ind');ind.set(qn('w:left'),'0');ind.set(qn('w:right'),'0');ind.set(qn('w:firstLine'),'0');pr.append(ind)
doc.core_properties.title='调试板技术方案与设计报告';doc.core_properties.author='待确认';doc.core_properties.subject='2026-12-08可修改设计初稿的方案汇总，非制造定稿';doc.core_properties.comments='由指定模板母版复制延续；未改EDA设计。'
uf=doc.settings.element.find(qn('w:updateFields'))
if uf is None:uf=OxmlElement('w:updateFields');doc.settings.element.append(uf)
uf.set(qn('w:val'),'true');doc.save(OUT)
assert hashlib.sha256(REF.read_bytes()).hexdigest()in contract
print(OUT);print('paragraphs',len(doc.paragraphs),'tables',len(doc.tables),'sections',len(doc.sections))
