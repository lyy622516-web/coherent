const words=['CH334F','CH9120','SN74LVC1G08DBVR','SY8120B1ABC','SGM2036-3.3YN5G','TYPE-C-31-M-12','FPC 30P 0.5mm','DGKYD111Q334AB2A2DP057','TUSB320LAI','TPS2553','100nF 0603','10k 0603'];
const results=await Promise.allSettled(words.map(async wd=>({wd,items:await eda.lib_Device.search(wd,undefined,undefined,undefined,3,1)})));
return {success:results.some(x=>x.status==='fulfilled'&&x.value.items.length),results};
