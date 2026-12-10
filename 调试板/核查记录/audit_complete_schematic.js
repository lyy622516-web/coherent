if(!await eda.dmt_Project.waitForReady('C:/Users/ASUS/Desktop/coherent/调试板/调试板.eprj3',10000))throw new Error('工程未就绪');
const sch=(await eda.dmt_Schematic.getAllSchematicsInfo())[0];if(sch.page.length!==8)throw new Error('图页数不符');
for(const page of sch.page){const t=await eda.dmt_EditorControl.openDocument(page.uuid);if(!t||!await eda.dmt_EditorControl.waitForDocumentReady(t,20000))throw new Error('图页未就绪:'+page.name);}
const sync=await eda.sch_Document.waitForAllDocsConsistent({timeoutMs:30000});if(!sync.ok)throw new Error(JSON.stringify(sync));
const netlist=await eda.sch_Netlist.getNetlist();if(!netlist)throw new Error('网表为空');
const erc=await eda.sch_Drc.check(true,false,true);if(!Array.isArray(erc))throw new Error('ERC未返回明细数组');
return {success:true,netlist,erc,ercPassed:erc.length===0,schematic:sch,sync};
