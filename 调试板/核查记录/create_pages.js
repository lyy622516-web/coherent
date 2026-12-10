const projectId='f1467b23d936ce61a8db456c3aadad78ed15b13ff1683baed4886a4b7f9dde82';
const sch='6a746ad9e47c29de';
if(!await eda.dmt_Project.waitForReady(projectId)) throw new Error('工程未就绪');
let all=await eda.dmt_Schematic.getAllSchematicsInfo();
const s=all.find(x=>x.uuid===sch); if(!s) throw new Error('未找到原理图');
const names=['01_UART与免选择合并','02_USB_Hub与TypeC','03_CH9120与网口','04_12V电源','05_30pin端机接口'];
for(let i=0;i<names.length;i++){
 let existing=s.page.find(x=>x.name===names[i]);
 if(existing) continue;
 let id=i===0?s.page[0].uuid:await eda.dmt_Schematic.createSchematicPage(sch);
 if(!id||!await eda.dmt_Schematic.modifySchematicPageName(id,names[i])) throw new Error('图页创建或改名失败:'+names[i]);
}
if(!await eda.dmt_Project.waitForReady(projectId)) throw new Error('图页创建后未就绪');
const after=await eda.dmt_Schematic.getAllSchematicsInfo();
if(after[0].page.length!==5) throw new Error('图页数不正确');
const p=await eda.sch_SourceDocument.waitForPersistReady({projectId,timeoutMs:20000}); if(!p.ok) throw new Error(JSON.stringify(p));
return {success:true,schematics:after,persist:p};
