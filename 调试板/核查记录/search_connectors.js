const words=['HDGC1251WR-4P','X6511WV-12H-C60D30','X6511WV-04H-C60D30','1nF 2kV'];
const results=await Promise.allSettled(words.map(async wd=>({wd,items:await eda.lib_Device.search(wd,undefined,undefined,undefined,8,1)})));
return {success:results.some(x=>x.status==='fulfilled'&&x.value.items.length),results};
