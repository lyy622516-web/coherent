const page='25df067513e34734';
const tab=await eda.dmt_EditorControl.openDocument(page);if(!tab||!await eda.dmt_EditorControl.waitForDocumentReady(tab,20000))throw new Error('图页未就绪');
const consistent=await eda.sch_Document.waitForAllDocsConsistent({timeoutMs:20000});if(!consistent.ok)throw new Error(JSON.stringify(consistent));
const text=await eda.sch_Netlist.getNetlist();if(!text||text.length<10)throw new Error('网表为空');
const file=await eda.sch_ManufactureData.getPngFile('调试板原理图阶段预览',{width:2400});if(!file||!file.size)throw new Error('PNG导出为空');
const saved=await eda.sys_FileSystem.saveFileToFileSystem('C:/Users/ASUS/Desktop/coherent/调试板/核查记录/原理图阶段预览.zip',file);if(!saved)throw new Error('预览保存失败');
return {success:true,netlist:text,preview:{name:file.name,size:file.size},consistent};
