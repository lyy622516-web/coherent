const words=['GRM43DR73D102KW01L','C1812C102KGRACTU','0603WAF4700T5E','TS-1187A-B-A-B','HDR 2x6 2.54','HDR 1x4 2.54'];
const results=await Promise.allSettled(words.map(async wd=>({wd,items:await eda.lib_Device.search(wd,undefined,undefined,undefined,5,1)})));
const esd=await eda.lib_Device.getByLcscIds('C7519');
return {success:results.some(x=>x.status==='fulfilled'&&x.value.items.length),results,esd};
