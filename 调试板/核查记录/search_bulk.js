const words=['EEEFK1A151P','EEE-FK1A151P','XAL6030-103MEB','SN74LVC1G04DBVR','2N7002-7-F'];
const results=await Promise.allSettled(words.map(async wd=>({wd,items:await eda.lib_Device.search(wd,undefined,undefined,undefined,3,1)})));
return {success:results.some(x=>x.status==='fulfilled'&&x.value.items.length),results};
