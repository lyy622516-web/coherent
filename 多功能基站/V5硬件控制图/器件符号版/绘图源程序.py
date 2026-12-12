from pathlib import Path
import json, math, html, re
from PIL import Image, ImageDraw, ImageFont

ROOT=Path(__file__).parent
ROOT.mkdir(exist_ok=True)
INK='#253746'; BLUE='#2266A1'; RF='#AC6224'; POWER='#AE3E45'; GREEN='#217D73'; PURPLE='#705099'; GRAY='#647482'
PAGES=[]
def page(name,title,sub,w=1800,h=1250):
 p={'name':name,'w':w,'h':h,'items':[]};PAGES.append(p)
 text(p,w/2,22,title,32,INK,'center');text(p,w/2,75,sub,17,GRAY,'center')
 line(p,[(50,115),(w-50,115)],'#C7D1D9',1)
 text(p,50,h-48,'V5端机 · 2026-12-02  |  功能引脚排列，不表示封装焊盘实际方位；数字为物理脚号。',14,GRAY)
 text(p,w-50,h-48,f'{len(PAGES):02d} / 05',14,GRAY,'right')
 return p
def rect(p,x,y,w,h,fill='white',stroke=INK,r=0,sw=1.6):p['items'].append(dict(k='rect',x=x,y=y,w=w,h=h,fill=fill,stroke=stroke,r=r,sw=sw))
def text(p,x,y,s,fs=17,c=INK,anchor='left',bold=False):
 s=re.sub(r'(\d)↔(\d)',r'\1—\2',s).replace('↔','双向')
 p['items'].append(dict(k='text',x=x,y=y,s=s,fs=fs,c=c,anchor=anchor,bold=bold))
def line(p,pts,c=BLUE,sw=2.1,arrow=False,both=False,dash=False):p['items'].append(dict(k='line',pts=pts,c=c,sw=sw,arrow=arrow,both=both,dash=dash))
def circle(p,x,y,r,fill='white',stroke=INK,sw=1.6):p['items'].append(dict(k='circle',x=x,y=y,r=r,fill=fill,stroke=stroke,sw=sw))
def poly(p,pts,fill='white',stroke=INK,sw=1.7):p['items'].append(dict(k='poly',pts=pts,fill=fill,stroke=stroke,sw=sw))
def dot(p,x,y,c=BLUE):circle(p,x,y,4,c,c)
def tag(p,x,y,s,c=BLUE,fs=16):text(p,x,y,s,fs,c)
def ground(p,x,y):
 line(p,[(x,y),(x,y+13)],INK,1.5)
 for yy,ww in [(13,15),(20,10),(27,5)]:line(p,[(x-ww,y+yy),(x+ww,y+yy)],INK,1.5)
def group(p,x,y,w,h,title):
 rect(p,x,y,w,h,'#F7F9FB','#D2DCE3',12,1);text(p,x+15,y+12,title,19,INK,bold=True)
def ic(p,x,y,w,h,ref,model,left=(),right=(),positions=None):
 rect(p,x,y,w,h,INK,INK,9)
 rect(p,x+8,y+8,w-16,h-16,'#2D4354','#526A7A',6,.9)
 circle(p,x+19,y+20,4,'#D6B168','#D6B168')
 text(p,x+w/2,y+22,ref,25,'white','center',True);text(p,x+w/2,y+55,model,17,'#DCE8EE','center')
 ports={}
 for side,ps in [('L',left),('R',right)]:
  for i,(key,label) in enumerate(ps):
   yy=positions[key] if positions and key in positions else y+105+(h-145)*i/max(1,len(ps)-1)
   if side=='L':
    rect(p,x-17,yy-5,17,10,'#C8A75B','#C8A75B',0,.4);line(p,[(x-40,yy),(x-17,yy)],INK,1.5)
    text(p,x+17,yy-10,label,15,'white');ports[key]=(x-40,yy)
   else:
    rect(p,x+w,yy-5,17,10,'#C8A75B','#C8A75B',0,.4);line(p,[(x+w+17,yy),(x+w+40,yy)],INK,1.5)
    text(p,x+w-17,yy-10,label,15,'white','right');ports[key]=(x+w+40,yy)
 return ports
def inv(p,x,y,ref):
 # input x-25,y; output x+95,y
 poly(p,[(x,y-32),(x,y+32),(x+65,y)],'white',GREEN,2.2);circle(p,x+73,y,8,'white',GREEN,2)
 line(p,[(x-25,y),(x,y)],GREEN);line(p,[(x+81,y),(x+105,y)],GREEN)
 text(p,x+30,y-65,ref+' 反相器',18,GREEN,'center',True)
 text(p,x-8,y+35,'2 / A',14,GREEN,'right');text(p,x+90,y+35,'4 / Y',14,GREEN)
 return (x-25,y),(x+105,y)
def resistor(p,x,y,ref,value,c=BLUE):
 line(p,[(x-22,y),(x,y)],c);rect(p,x,y-7,48,14,'white',c,0,1.7);line(p,[(x+48,y),(x+70,y)],c)
 text(p,x+24,y-36,ref+' '+value,14,c,'center')
 return (x-22,y),(x+70,y)
def divider(p,x,y,series,shunt):
 a,b=resistor(p,x,y,series,'1kΩ');dot(p,x+85,y);line(p,[b,(x+105,y)],BLUE)
 line(p,[(x+85,y),(x+85,y+27)],BLUE);rect(p,x+78,y+27,14,38,'white',BLUE,0,1.6);ground(p,x+85,y+65)
 text(p,x+105,y+29,shunt+' 2kΩ',13,GRAY)
 return a,(x+105,y)
def spdt(p,x,y,ref,ctrl_bottom=False,adg=False,mirror=False):
 w=245;h=150
 rect(p,x,y,w,h,'white','#9BAEBB',7,1.4);text(p,x+w/2,y+11,ref+('  ADG918' if adg else '  MXD8625C'),16,INK,'center',True)
 # Common at left unless mirrored. Selected paths are alternative, not simultaneous shorts.
 if not mirror:
  common=(x-35,y+88);p1=(x+w+35,y+65);p2=(x+w+35,y+119)
  c0=(x+65,y+88);a=(x+175,y+65);b=(x+175,y+119)
  line(p,[common,c0],RF);line(p,[a,p1],RF);line(p,[b,p2],RF)
 else:
  common=(x+w+35,y+88);p1=(x-35,y+65);p2=(x-35,y+119)
  c0=(x+180,y+88);a=(x+70,y+65);b=(x+70,y+119)
  line(p,[common,c0],RF);line(p,[a,p1],RF);line(p,[b,p2],RF)
 circle(p,*c0,4,'white',RF);circle(p,*a,4,'white',RF);circle(p,*b,4,'white',RF)
 # normal SPDT: zero -> top RF1. ADG: zero -> bottom RF2
 line(p,[c0,b if adg else a],RF,2.4)
 line(p,[c0,a if adg else b],RF,1.3,dash=True)
 text(p,x+120,y+54,'1' if adg else '0',13,RF,'center');text(p,x+120,y+112,'0' if adg else '1',13,RF,'center')
 text(p,x+10 if not mirror else x+w-10,y+37,('4 RFC' if adg else '5 ANT'),13,RF,'left' if not mirror else 'right')
 text(p,x+w-10 if not mirror else x+10,y+36,('8 RF1' if adg else '3 RF1'),13,RF,'right' if not mirror else 'left')
 text(p,x+w-10 if not mirror else x+10,y+130,('5 RF2' if adg else '1 RF2'),13,RF,'right' if not mirror else 'left')
 ctrl=(x+w/2,y+h+30) if ctrl_bottom else (x+w/2,y-30)
 line(p,[ctrl,(ctrl[0],y+h if ctrl_bottom else y)],BLUE)
 text(p,ctrl[0]+9,ctrl[1]-16 if ctrl_bottom else ctrl[1]+4,'2 CTRL' if adg else '6 V1',13,BLUE)
 return {'com':common,'rf1':p1,'rf2':p2,'ctrl':ctrl}
def amp(p,x,y,ref,label,w=140):
 poly(p,[(x,y-45),(x,y+45),(x+w,y)],'white',RF,2)
 line(p,[(x-25,y),(x,y)],RF);line(p,[(x+w,y),(x+w+25,y)],RF)
 text(p,x+w*.38,y-17,ref,20,RF,'center',True);text(p,x+w*.38,y+9,label,13,RF,'center')
 return (x-25,y),(x+w+25,y)
def xtal(p,x,y,ref,label):
 rect(p,x,y,210,95,'white',INK,6);text(p,x+105,y+9,ref+' '+label,16,INK,'center',True)
 pts=[(x+25+i*4,y+61+11*math.sin(i*math.pi/8)) for i in range(40)];line(p,pts,GREEN,1.7)
 line(p,[(x+210,y+60),(x+250,y+60)],RF);line(p,[(x+105,y+95),(x+105,y+125)],POWER)
 text(p,x+215,y+36,'3 OUT',12,RF);text(p,x+113,y+104,'4 VCC',12,POWER)
 return (x+250,y+60),(x+105,y+125)
def ldo(p,x,y,ref,voltage):
 rect(p,x,y,215,85,INK,INK,6);text(p,x+107,y+8,ref+' SGM2036',16,'white','center',True)
 text(p,x+107,y+34,voltage,17,'white','center');text(p,x+12,y+60,'3 EN',13,'white');text(p,x+200,y+60,'5 OUT',13,'white','right')
 a=(x-30,y+68);b=(x+245,y+68);line(p,[a,(x,y+68)],BLUE);line(p,[(x+215,y+68),b],POWER)
 return a,b
def caption(p,x,y,s,c=GRAY,fs=16):text(p,x,y,s,fs,c)

# 01: package-like chips and recognizable functional symbols.
p=page('01_器件控制总图','V5端机 MCU器件控制总图','总图按控制关系排布；细脚号和反相逻辑在后续详图展开。蓝：控制/总线  橙：射频  红：供电  绿：反相。')
u=ic(p,700,380,345,470,'U1','FM15F366',left=[('pc4','PC4 · 1'),('pc8','PC8 · 3'),('pc9','PC9 · 4'),('pd3','PD3 · 6'),('pf3','PF3 · 9')],right=[('q','PA8～13 · 31～36'),('rst','PA15 · 38'),('irq','PC3 · 40'),('tc','PC2 · 39'),('gpio','PA14 / PF4 / PE1'),('spi','PA4～7 · 26～29')])
group(p,50,145,470,240,'天线 / RX / LO 选路')
spdt(p,105,225,'U15/U23/U24')
line(p,[u['pc4'],(615,u['pc4'][1]),(615,195),(227.5,195)],BLUE,2,True)
caption(p,530,165,'PC4：同相/反相分支',BLUE,14)
group(p,50,395,470,225,'外接移相器 / 板内直通')
spdt(p,105,465,'U11 / U12');text(p,387,495,'经U13\n互补\n控制',17,GREEN)
line(p,[u['pc8'],(585,u['pc8'][1]),(585,435),(227.5,435)],BLUE,2,True)
group(p,50,630,470,195,'48 MHz 参考选择')
xtal(p,85,690,'U7','TCXO')
rect(p,350,690,145,95,INK,INK,6);text(p,422.5,699,'U8',21,'white','center',True);text(p,422.5,729,'ADG918',15,'white','center')
line(p,[(310,750),(350,750)],RF);line(p,[(495,750),(535,750)],BLUE);text(p,362,761,'5 RF2',11,'white');text(p,483,761,'2 CTRL',11,'white','right')
line(p,[u['pc9'],(565,u['pc9'][1]),(565,750),(535,750)],BLUE,2,True)
group(p,50,860,470,260,'发射 / 接收供电使能')
ldo(p,90,909,'U30 / U36','驱动供电 / 栅极偏置');ldo(p,90,1020,'U29','接收放大器供电')
line(p,[u['pd3'],(605,u['pd3'][1]),(605,895),(60,895),(60,977)],BLUE,2,True)
line(p,[u['pf3'],(635,u['pf3'][1]),(635,1005),(60,1005),(60,1088)],BLUE,2,True)
v=ic(p,1310,155,365,310,'U5','FM13RD1616E',left=[('q','QSPI · 34～39'),('rst','NRST · 33'),('irq','NIRQ0 · 30'),('tc','TCXO_E · 46')])
for i,key in enumerate(['q','rst','irq','tc']):
 a=u[key];b=v[key];x=1110+i*35
 line(p,[a,(x,a[1]),(x,b[1]),b],BLUE,2,True,key in ['q'])
 if key=='irq':p['items'][-1]['arrow']=False;p['items'][-1]['both']=False;line(p,[b,(x,b[1]),(x,a[1]),a],BLUE,2,True)
s=ic(p,1310,550,365,235,'U41','GD32E232',left=[('g','PA4 / PA3 / PA5')])
line(p,[u['gpio'],(1240,u['gpio'][1]),(1240,s['g'][1]),s['g']],BLUE,2,True,True)
text(p,1340,805,'ADC → U14 检波\n并口 → U17 / U22 衰减器',17,GRAY)
e=ic(p,1310,930,365,175,'U2','W5500',left=[('spi','SCLK / MISO / MOSI / CS')])
line(p,[u['spi'],(1180,u['spi'][1]),(1180,e['spi'][1]),e['spi']],BLUE,2,True,True)
caption(p,700,930,'QSPI：主控 ↔ 读写器\nGPIO协同：主控 ↔ 从控\n从控对外UART不等于主从通信',GRAY,18)
caption(p,700,1055,'接线基准：当前PCB。PC8/PC9原理图\n层级端口未完整连接，详见随图说明。',POWER,16)

# 02: real inverter and contact symbols, function labels on each pin.
p=page('02_射频开关触点与反相','射频开关 控制脚与内部触点','MXD8625C：控制0 → 5↔3；控制1 → 5↔1。实线/虚线标出两种可选触点，不表示两个触点同时导通。',1800,1350)
group(p,45,145,1710,540,'PC4：U23 / U24同相，U15反相')
a=ic(p,90,260,210,240,'U1','FM15F366',right=[('pc4','PC4 · 1')])['pc4']
d0,d1=divider(p,470,205,'R44','R42');line(p,[a,(390,a[1]),(390,205),d0],BLUE)
s23=spdt(p,745,245,'U23');s24=spdt(p,1250,245,'U24')
line(p,[d1,(867.5,205),(1372.5,205),(1372.5,215)],BLUE);line(p,[(867.5,205),s23['ctrl']],BLUE);dot(p,867.5,205)
ia,iy=inv(p,490,540,'U16');line(p,[(390,a[1]),(390,540),ia],BLUE);dot(p,390,a[1])
r0,r1=divider(p,730,540,'R43','R41');line(p,[iy,r0],GREEN)
s15=spdt(p,1250,485,'U15',True)
line(p,[r1,(1100,540),(1100,665),(1372.5,665),s15['ctrl']],BLUE)
caption(p,1055,287,'3 → LO2 / U10.4',RF,14);caption(p,1055,341,'1 → u25放大输出',RF,14)
caption(p,1555,287,'3 → RX2 / U10.3',RF,14);caption(p,1555,341,'1 → RX1 / U18.4',RF,14)
caption(p,1555,527,'3 → P4.2滤波支路',RF,14);caption(p,1555,581,'1 → U10主射频链',RF,14)
caption(p,730,437,'U16：2脚A输入，4脚Y输出\n3脚GND，5脚2.8V，1脚NC',GREEN,16)
caption(p,90,607,'PC4=0：U23/U24接5↔3，U15接5↔1。\nPC4=1：U23/U24接5↔1，U15接5↔3。',INK,16)
group(p,45,720,1710,505,'PC8：U11同相，U12经过U13反相')
a=ic(p,90,815,210,230,'U1','FM15F366',right=[('pc8','PC8 · 3')])['pc8']
r0,r1=divider(p,470,780,'R34','R32');line(p,[a,(390,a[1]),(390,780),r0],BLUE)
s11=spdt(p,745,850,'U11');s12=spdt(p,1250,850,'U12',True)
line(p,[r1,(867.5,780),s11['ctrl']],BLUE)
ia,iy=inv(p,490,1110,'U13');line(p,[(670,780),(670,1030),(440,1030),(440,1110),ia],BLUE);dot(p,670,780);line(p,[r1,(670,780)],BLUE)
line(p,[iy,(1372.5,1110),s12['ctrl']],GREEN)
caption(p,1055,892,'3 → C132 → RF2',RF,14);caption(p,1055,946,'1 → 直通节点 N_INT',RF,14)
caption(p,1555,892,'3 → 直通节点 N_INT',RF,14);caption(p,1555,946,'1 ← C133 ← RF3',RF,14)
caption(p,740,1055,'U13：2脚输入，4脚反相输出；3脚GND，5脚2.8V。\nN_INT即U11.1与U12.3的直接连接，未通过移相器。',GREEN,15)
caption(p,90,1190,'PC8=0：RF2 → 外挂移相器 → RF3；PC8=1：板内直通。C132/C133标NC，需核对实装。',INK,16)

# 03: source selector and power regulators, independently controlled domains.
p=page('03_时钟选择与电源使能','时钟选择 与 发射/接收电源控制','开关控制与电源控制分开表达。蓝线为控制，红线为供电/偏置；关闭栅极偏置不等于切断LDMOS漏极电源。',1800,1450)
group(p,45,145,1710,575,'参考时钟：PC9选择来源，PC2控制内置TCXO供电')
u=ic(p,85,200,230,355,'U1','FM15F366',right=[('pc9','PC9 · 4'),('pc2','PC2 · 39')],positions={'pc9':330,'pc2':480})
sw=spdt(p,935,205,'U8',True,True,True)
v=ic(p,1400,195,280,305,'U5','FM13RD1616E',left=[('clk','TCXO · 49'),('en','TCXO_E · 46')],right=[('out','TCXO_SUPPLY · 47')],positions={'clk':293,'en':435,'out':435})
line(p,[sw['com'],v['clk']],RF,2.5,True);caption(p,1235,264,'C95',RF,14)
xt,vs=xtal(p,570,365,'U7','48 MHz TCXO')
line(p,[xt,(865,xt[1]),(865,sw['rf2'][1]),sw['rf2']],RF,2.2,True);caption(p,795,372,'C96 → 5脚',RF,14)
line(p,[(580,sw['rf1'][1]),sw['rf1']],RF,2.2,True);caption(p,580,215,'RF5.1 → C91 → 8脚',RF,16)
caption(p,570,168,'外部RF1与RF6共网；RF6至RF5连接待确认',GRAY,14)
r0,r1=divider(p,460,580,'R31','R30');line(p,[u['pc9'],(390,330),(390,580),r0],BLUE)
line(p,[r1,(1057.5,580),sw['ctrl']],BLUE);caption(p,750,548,'EX_CTL → R27=100Ω → U8.2',BLUE,16)
line(p,[u['pc2'],(410,480),(410,660),(1330,660),(1330,435),v['en']],BLUE,2,True)
line(p,[v['out'],(1735,435),(1735,700),(675,700),vs],POWER,2.1,True);caption(p,1040,674,'U5.47 → L35 → U7.4供电',POWER,16)
caption(p,90,600,'PC9=0：内置U7；PC9=1：外部RF5。\nPC2=0：关闭内置供电；PC2=1：使能。',INK,16)
group(p,45,755,1710,575,'电源使能：无反相器，EN高开、低关')
u=ic(p,85,820,230,380,'U1','FM15F366',right=[('pd3','PD3 · 6'),('pf3','PF3 · 9')],positions={'pd3':925,'pf3':1190})
for y,ref,voltage in [(830,'U30','5 V 驱动供电'),(995,'U36','约2.64 V 栅极偏置'),(1160,'U29','5 V 接收放大供电')]:
 en,out=ldo(p,650,y,ref,voltage)
 src=u['pd3'] if ref!='U29' else u['pf3'];xx=460 if ref!='U29' else 520
 line(p,[src,(xx,src[1]),(xx,en[1]),en],BLUE,2,True)
 if ref=='U30':
  amp(p,1320,y+68,'u9','FW1103');line(p,[out,(1250,out[1]),(1250,y-25),(1485,y-25),(1485,y+68)],POWER,2,True)
  caption(p,1000,y+20,'5 OUT → L38 → u9.7\n偏置网络 → u9.1',POWER,15)
 elif ref=='U36':
  # FET gate/drain/source icon.
  gx=1370;gy=y+68;line(p,[(gx-40,gy),(gx,gy)],POWER);line(p,[(gx,gy-30),(gx,gy+30)],INK,2.4);line(p,[(gx+12,gy-30),(gx+12,gy+30)],INK,2.4)
  line(p,[(gx+12,gy-25),(gx+55,gy-25),(gx+55,gy-65)],POWER);line(p,[(gx+12,gy+25),(gx+55,gy+25),(gx+55,gy+55)],INK);ground(p,gx+55,gy+55)
  line(p,[out,(gx-40,gy)],POWER,2,True);text(p,gx+80,gy-24,'LDMOS1\n2 Gate / 1 Drain / 3 Source',16,INK)
  caption(p,1020,y+20,'U36.5 → R37 → 2脚Gate',POWER,15);caption(p,1320,y-33,'1脚Drain仍接ADP_IN',POWER,15)
 else:
  line(p,[out,(1150,out[1]),(1150,y-10),(1705,y-10)],POWER,2)
  for k,refa in enumerate(['u19','u20','u25']):
   amp(p,1270+k*160,y+68,refa,'FW1103',90)
   xx=1385+k*160;line(p,[(xx,y-10),(xx,y+68)],POWER,2,True);dot(p,xx,y-10,POWER);text(p,xx+5,y+27,'7',13,POWER)
dot(p,460,925)
caption(p,85,1280,'U17/U22衰减器、U14检波器由U34常开支路供电；PF3不关闭它们。USB两路和W5500供电也无MCU断电控制。',GRAY,15)
caption(p,55,1360,'时钟待核实：U8.3接地、R25/R26供电装配和控制电压；此图不将存在疑点的电路宣称为已验证可工作。',POWER,15)

# 04: actual pin-to-pin wiring. QSPI is fully expanded rather than one textbox.
p=page('04_QSPI主从与以太网','通信详图 QSPI / 主从GPIO / W5500','连线直接落在两端引脚；QSPI数据双向，中断返回主控。三条主从GPIO的协议与逐线方向仍待定义。',2000,1450)
qnames=[('sck','PA8 · 31'),('d0','PA9 · 32'),('d1','PA10 · 33'),('d2','PA11 · 34'),('d3','PA12 · 35'),('ssn','PA13 · 36'),('rst','PA15 · 38'),('irq','PC3 · 40')]
u=ic(p,100,165,330,585,'U1','FM15F366',right=qnames,positions={k:285+54*i for i,(k,l) in enumerate(qnames)})
vnames=[('sck','39 · SCK'),('d0','38 · DATA0'),('d1','37 · DATA1'),('d2','36 · DATA2'),('d3','35 · DATA3'),('ssn','34 · SSN'),('rst','33 · NRST'),('irq','30 · NIRQ0')]
v=ic(p,1500,165,350,585,'U5','FM13RD1616E',left=vnames,positions={k:285+54*i for i,(k,l) in enumerate(vnames)})
for i,(key,lab) in enumerate(qnames):
 y=u[key][1];r='R'+str(14+i) if i<6 else ('R20' if key=='rst' else '')
 if r:
  a,b=resistor(p,915,y,r,'',BLUE);line(p,[u[key],a],BLUE,2,False,key.startswith('d'));line(p,[b,v[key]],BLUE,2,True,key.startswith('d'))
 else:line(p,[v[key],u[key]],PURPLE,2,True)
 text(p,1160,y-25,{'sck':'SCK →','d0':'DATA0 ↔','d1':'DATA1 ↔','d2':'DATA2 ↔','d3':'DATA3 ↔','ssn':'SSN：0选中 / 1释放','rst':'NRST：0复位 / 1释放','irq':'FIFO中断；有效极性待配置'}[key],16,BLUE if key!='irq' else PURPLE)
group(p,50,800,1050,565,'主MCU ↔ 从MCU：三条GPIO直接互连')
u=ic(p,110,865,255,400,'U1','GPIO局部',right=[('a','PA14 · 37'),('b','PF4 · 10'),('c','PE1 · 22')],positions={'a':980,'b':1085,'c':1190})
v=ic(p,755,865,290,400,'U41','GD32E232',left=[('a','10 · PA4'),('b','9 · PA3'),('c','11 · PA5')],positions={'a':980,'b':1085,'c':1190})
for key,ref in [('a','R1'),('b','R2'),('c','R65')]:
 a,b=resistor(p,540,u[key][1],ref,'33Ω');line(p,[u[key],a],BLUE,2);line(p,[b,v[key]],BLUE,2)
caption(p,110,1290,'不是UART/SPI协议的已定义实现；R65节点还接P1.4。\n从控PB6/PB7经P1对外UART，不能当作这三条GPIO。',GRAY,16)
group(p,1130,800,820,565,'主MCU ↔ W5500：SPI总线')
u=ic(p,1180,875,235,385,'U1','SPI局部',right=[('sck','PA4 · 26'),('mi','PA5 · 27'),('mo','PA6 · 28'),('cs','PA7 · 29')],positions={'sck':980,'mi':1050,'mo':1120,'cs':1190})
v=ic(p,1680,875,235,385,'U2','W5500',left=[('sck','33 SCLK'),('mi','34 MISO'),('mo','35 MOSI'),('cs','32 SCSn')],positions={'sck':980,'mi':1050,'mo':1120,'cs':1190})
for key in ['sck','mi','mo','cs']:
 line(p,[v[key],u[key]] if key=='mi' else [u[key],v[key]],BLUE,2,True)
caption(p,1180,1290,'SCSn低有效。U2.36 INTn、U2.37 RSTn\n只有上拉，当前没有连接主控GPIO。',GRAY,16)

# 05: short functional process with component icons; lower half actual AGC wiring.
p=page('05_盘存流程与AGC引脚','器件交互流程 与 AGC控制引脚','上半部依据技术方案表示功能过程，不代表当前固件已实现。下半部为PCB确认的ADC、数据与LE接线。',2000,1650)
for x,ref,model in [(105,'上位机','UART / 以太网'),(650,'U1','FM15F366'),(1200,'U5','FM13RD1616E')]:
 if ref=='上位机':
  rect(p,x,185,270,145,'white',INK,6);rect(p,x+10,195,250,118,'#F1F6FA',INK,2);line(p,[(x+135,330),(x+135,355),(x+60,355),(x+210,355)],INK);text(p,x+135,235,'上位机',25,INK,'center');text(p,x+135,274,model,17,GRAY,'center')
 else:ic(p,x,185,270,180,ref,model)
line(p,[(390,260),(610,260)],BLUE,2.5,True);caption(p,410,208,'① 模式/盘存命令',BLUE,17)
line(p,[(960,260),(1160,260)],BLUE,2.5,True,True);caption(p,970,208,'② QSPI配置/读FIFO',BLUE,16)
line(p,[(1510,260),(1770,260)],RF,2.5,True,True)
# tag/antenna physical symbols.
line(p,[(1820,240),(1820,350)],RF,2);poly(p,[(1785,200),(1855,200),(1820,245)],'white',RF,2);text(p,1820,370,'天线 / 标签',19,RF,'center')
caption(p,1515,190,'③ CW / Query / ACK',RF,16);caption(p,1515,296,'④ RN16 / EPC返回',RF,16)
caption(p,105,425,'U1负责协议、模式与结果上报；U5负责RFID射频/基带交互。U41在选通相应增益链时执行检测与衰减控制。',INK,19)
line(p,[(50,490),(1950,490)],'#C7D1D9',1)
text(p,65,520,'AGC实际接线：共用7位数据，独立LE，不含反相器',25,INK,bold=True)
u=ic(p,300,700,340,740,'U41','GD32E232',left=[('adc','PA0 · 6')],right=[('d0','PB1 · 15'),('d1','PB2 · 16'),('d2','PA8 · 18'),('d3','PA9 · 19'),('d4','PA10 · 20'),('d5','PA11 · 21'),('d6','PA12 · 22'),('le1','PA7 · 13'),('le2','PB0 · 14')],positions={'adc':1030,**{'d'+str(i):850+i*48 for i in range(7)},'le1':1280,'le2':1370})
det=ic(p,55,785,145,190,'U14','MS2351',right=[('v','6 V_UP')],positions={'v':900})
line(p,[det['v'],(250,900),(250,1030),u['adc']],PURPLE,2,True);caption(p,65,1010,'3脚VSET与6脚V_UP同网\n2脚EN接8脚VPOS\nPA0只采样，不控制使能',PURPLE,15)
pins=[1,24,23,22,21,20,19]
pos1={'d'+str(i):775+i*35 for i in range(7)};pos1['le']=1045
pos2={'d'+str(i):1230+i*35 for i in range(7)};pos2['le']=1495
a=ic(p,1350,665,350,435,'U17','HGC2005LP4',left=[('d'+str(i),str(n)+' · D'+str(i)) for i,n in enumerate(pins)]+[('le','16 · LE')],positions=pos1)
b=ic(p,1350,1120,350,435,'U22','HGC2005LP4',left=[('d'+str(i),str(n)+' · D'+str(i)) for i,n in enumerate(pins)]+[('le','16 · LE')],positions=pos2)
for i in range(7):
 k='d'+str(i);src=u[k];xx=850+i*42
 line(p,[src,(xx,src[1]),(xx,a[k][1]),a[k]],BLUE,1.7)
 line(p,[(xx,src[1]),(xx,b[k][1]),b[k]],BLUE,1.7);dot(p,xx,src[1])
line(p,[u['le1'],(740,1280),(740,600),(1250,600),(1250,a['le'][1]),a['le']],GREEN,2,True);caption(p,830,568,'PA7 → R52 → U17.16 LE_A1',GREEN,16)
line(p,[u['le2'],(780,1370),(780,1575),(1250,1575),(1250,b['le'][1]),b['le']],GREEN,2,True);caption(p,840,1540,'PB0 → R55 → U22.16 LE_A2',GREEN,16)
caption(p,1730,780,'D0：0.25dB\nD1：0.5dB\nD2：1dB\nD3：2dB\nD4：4dB\nD5：8dB\nD6：16dB',INK,16)
caption(p,1730,1235,'两颗3脚P/S接地\n17脚CLK接地\n18脚串行输入接地\n并口模式\n最大31.75dB',INK,16)
caption(p,300,1465,'采样 → 中值滤波 → 计算衰减 → 两个LE低\n→ 设置D0～D6 → 目标LE高更新 → 拉低保持 → 再采样',INK,17)

def arrow_points(a,b,size=9):
 dx=b[0]-a[0];dy=b[1]-a[1];L=math.hypot(dx,dy) or 1;ux=dx/L;uy=dy/L
 return [b,(b[0]-size*ux+size*.45*uy,b[1]-size*uy-size*.45*ux),(b[0]-size*ux-size*.45*uy,b[1]-size*uy+size*.45*ux)]
def svg(p):
 out=[f'<svg xmlns="http://www.w3.org/2000/svg" width="{p["w"]}" height="{p["h"]}" viewBox="0 0 {p["w"]} {p["h"]}"><rect width="100%" height="100%" fill="white"/>']
 for s in p['items']:
  k=s['k']
  if k=='rect':out.append(f'<rect x="{s["x"]}" y="{s["y"]}" width="{s["w"]}" height="{s["h"]}" rx="{s["r"]}" fill="{s["fill"]}" stroke="{s["stroke"]}" stroke-width="{s["sw"]}"/>')
  elif k=='circle':out.append(f'<circle cx="{s["x"]}" cy="{s["y"]}" r="{s["r"]}" fill="{s["fill"]}" stroke="{s["stroke"]}" stroke-width="{s["sw"]}"/>')
  elif k=='poly':out.append(f'<polygon points="'+ ' '.join(f'{x},{y}' for x,y in s['pts'])+f'" fill="{s["fill"]}" stroke="{s["stroke"]}" stroke-width="{s["sw"]}"/>')
  elif k=='line':
   out.append('<polyline points="'+' '.join(f'{x},{y}' for x,y in s['pts'])+f'" fill="none" stroke="{s["c"]}" stroke-width="{s["sw"]}"'+(' stroke-dasharray="7 5"' if s['dash'] else '')+'/>')
   for a,b in ([s['pts'][-2:]] if s['arrow'] else [])+([list(reversed(s['pts'][:2]))] if s['both'] else []):out.append('<polygon points="'+' '.join(f'{x},{y}' for x,y in arrow_points(a,b))+f'" fill="{s["c"]}"/>')
  elif k=='text':
   anchor={'left':'start','center':'middle','right':'end'}[s['anchor']]
   for i,l in enumerate(s['s'].split('\n')):out.append(f'<text x="{s["x"]}" y="{s["y"]+s["fs"]*(1+i*1.35)}" font-family="Microsoft YaHei, sans-serif" font-size="{s["fs"]}" font-weight="'+('bold' if s['bold'] else 'normal')+f'" fill="{s["c"]}" text-anchor="{anchor}">{html.escape(l)}</text>')
 out.append('</svg>');return ''.join(out)
def png(p,path):
 im=Image.new('RGB',(p['w'],p['h']),'white');d=ImageDraw.Draw(im)
 for s in p['items']:
  k=s['k']
  if k=='rect':d.rounded_rectangle((s['x'],s['y'],s['x']+s['w'],s['y']+s['h']),radius=s['r'],fill=s['fill'],outline=s['stroke'],width=max(1,round(s['sw'])))
  elif k=='circle':d.ellipse((s['x']-s['r'],s['y']-s['r'],s['x']+s['r'],s['y']+s['r']),fill=s['fill'],outline=s['stroke'],width=max(1,round(s['sw'])))
  elif k=='poly':d.polygon(s['pts'],fill=s['fill']);d.line(s['pts']+[s['pts'][0]],fill=s['stroke'],width=max(1,round(s['sw'])))
  elif k=='line':
   if s['dash']:
    for a,b in zip(s['pts'],s['pts'][1:]):
     ll=math.dist(a,b)
     for t in range(0,math.ceil(ll),12):
      t2=min(t+7,ll);d.line([(a[0]+(b[0]-a[0])*t/ll,a[1]+(b[1]-a[1])*t/ll),(a[0]+(b[0]-a[0])*t2/ll,a[1]+(b[1]-a[1])*t2/ll)],fill=s['c'],width=max(1,round(s['sw'])))
   else:d.line(s['pts'],fill=s['c'],width=max(1,round(s['sw'])))
   for a,b in ([s['pts'][-2:]] if s['arrow'] else [])+([list(reversed(s['pts'][:2]))] if s['both'] else []):d.polygon(arrow_points(a,b),fill=s['c'])
  elif k=='text':
   f=ImageFont.truetype('C:/Windows/Fonts/msyhbd.ttc' if s['bold'] else 'C:/Windows/Fonts/msyh.ttc',s['fs'])
   for i,l in enumerate(s['s'].split('\n')):
    w=d.textlength(l,font=f);xx=s['x']-({'left':0,'center':w/2,'right':w}[s['anchor']]);d.text((xx,s['y']+i*s['fs']*1.35),l,font=f,fill=s['c'])
 im.save(path)

(ROOT/'矢量图元.json').write_text(json.dumps(PAGES,ensure_ascii=False),encoding='utf-8')
for p in PAGES:
 (ROOT/(p['name']+'.svg')).write_text(svg(p),encoding='utf-8');png(p,ROOT/(p['name']+'_设计预览.png'))
print('generated',len(PAGES),'pages',sum(len(p['items']) for p in PAGES),'editable primitives')
