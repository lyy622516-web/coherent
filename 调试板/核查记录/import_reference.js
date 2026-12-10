const file=await eda.sys_FileSystem.readFileFromFileSystem('C:/Users/ASUS/Desktop/coherent/调试板/核查记录/参考板导入.zip');
if(!file || file.size===0) throw new Error('参考文件读取失败');
const imported=await eda.sys_FileManager.importProjectByProjectFile(file,'Altium Designer',undefined,{operation:'Offline Client Local Path',folderPath:'C:/Users/ASUS/Desktop/coherent/调试板'});
if(!imported?.uuid) throw new Error('导入未返回工程UUID');
return {success:true,project:imported};
