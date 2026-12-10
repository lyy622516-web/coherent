const projectId='f1467b23d936ce61a8db456c3aadad78ed15b13ff1683baed4886a4b7f9dde82';
const pages=await eda.dmt_Schematic.getAllSchematicsInfo();if(pages.length!==1)throw new Error('原理图数量异常');
const map={U3:['1','2','5','14','15','16','17','18'],U5:['2','13','17','21','22','23'],U6:['1','2','12','13','21','23','24','25'],U2:['4'],J2:['A8','B8'],J3:['A8','B8'],J4:['A8','B8']};
const pageMap={U3:'01_UART与免选择合并',U5:'02_USB_Hub与TypeC',U6:'03_CH9120与网口',U2:'04_12V电源',J2:'02_USB_Hub与TypeC',J3:'02_USB_Hub与TypeC',J4:'02_USB_Hub与TypeC'};
let count=0;
for(const [des,pins] of Object.entries(map)){const ident={projectId,schematicName:'Schematic1',pageName:pageMap[des]};const c=await eda.sch_SourcePrimitiveComponent.get({...ident,designator:des});if(!c.ok)throw new Error(JSON.stringify(c));for(const n of pins){const pin=c.value.pins.find(x=>x.pinNumber===n);if(!pin)throw new Error('无引脚:'+des+'.'+n);const v=await eda.sch_SourcePin.setNoConnect({...ident,primitiveId:c.value.primitiveId,pinId:pin.pinId,noConnect:true});if(!v.ok)throw new Error(JSON.stringify(v));count++;}}
const notes=[
['01_UART与免选择合并','共用UART：两路TX经与门合并，无跳帽、无选择信号。仅允许一路发送，另一路须保持空闲高电平。\nCH341T使用3.3V及12MHz晶体；20pF为振荡电容初值，需实测核验。库14脚NC实际为SLP#，本设计不接。'],
['02_USB_Hub与TypeC','USB扩展坞：J2上行接PC；J3接移相器；J4接时钟模块；Hub内部下行3接CH341T。\n阶段稿：下行CC检测、VBUS开关及保护尚未完成；不得按当前图直接生产。第4内部端口预留。'],
['03_CH9120与网口','CH9120采用32MHz晶体；CH_VCC为内部电源节点，与外部3.3V分开。\n库27脚RSET实际为恢复出厂RESET，28脚TXPCS实际为TCPCS。CH9120与W5500各用独立RJ45，外围待补齐。'],
['04_12V电源','保留原Buck接3.3V LDO结构作为设计起点；原147k/22k分压对应4.61V，不是3.6V。\n固定SGM2036-3.3的4脚为BP；原SMBJ58A保护需重新协调。USB5V电源、输入保护和本地负载核算尚未完成。'],
['05_30pin端机接口','30pin / 0.5mm：依用户图保留1至30脚，去掉原图31脚。\n本连接器库额外31/32为固定焊脚，非新增排线信号。GD_SWCDIO按SWDIO信号用途统一为GD_SWDIO；线缆须核验1对1映射。']];
for(const [pageName,text] of notes){const v=await eda.sch_SourcePrimitiveText.add({projectId,schematicName:'Schematic1',pageName,text,x:80,y:780,rotation:0});if(!v.ok)throw new Error(JSON.stringify(v));}
const persist=await eda.sch_SourceDocument.waitForPersistReady({projectId,timeoutMs:30000});if(!persist.ok)throw new Error(JSON.stringify(persist));
return {success:true,noConnectPins:count,notes:notes.length,persist};
