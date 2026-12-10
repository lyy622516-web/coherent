if(!await eda.dmt_Project.waitForReady('C:/Users/ASUS/Desktop/coherent/调试板/调试板.eprj3',10000))throw new Error('工程未就绪');
const s=(await eda.dmt_Schematic.getAllSchematicsInfo())[0];if(s?.uuid!=='6a746ad9e47c29de')throw new Error('目标原理图不符');
const names=['06_USB5V与Hub电源','07_TypeC下行供电','08_W5500网口'];
for(const name of names){if(s.page.some(x=>x.name===name))continue;const id=await eda.dmt_Schematic.createSchematicPage(s.uuid);if(!id||!await eda.dmt_Schematic.modifySchematicPageName(id,name))throw new Error('创建图页失败:'+name);}
if(!await eda.dmt_Project.waitForReady())throw new Error('工程树未就绪');
const after=await eda.dmt_Schematic.getAllSchematicsInfo();if(after[0].page.length!==8)throw new Error('图页数不符');
const persist=await eda.sch_SourceDocument.waitForPersistReady({projectId:after[0].parentProjectUuid,timeoutMs:30000});if(!persist.ok)throw new Error(JSON.stringify(persist));return {success:true,schematics:after,persist};
