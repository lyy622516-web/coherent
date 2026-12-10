const sync=await eda.sch_Document.waitForAllDocsConsistent({timeoutMs:30000});if(!sync.ok)throw new Error(JSON.stringify(sync));
const f=await eda.sch_ManufactureData.getPngFile('调试板原理图校核',{width:2400});if(!f?.size)throw new Error('原理图图像导出失败');
const saved=await eda.sys_FileSystem.saveFileToFileSystem('C:/Users/ASUS/Desktop/coherent/调试板/核查记录/原理图完整预览.zip',f);if(!saved)throw new Error('预览保存失败');
const netlist=await eda.sch_Netlist.getNetlist();if(!netlist)throw new Error('网表为空');return {success:true,size:f.size,netlist};
