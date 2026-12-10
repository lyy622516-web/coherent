const words=['0603WAF1473T5E','0603WAF2202T5E','SWPA4030S4R7MT','CL32A226KAJNNNE','CL10A475KA8NQNC','TPS54302DDCR','TLV1117LV33DCYR','TPS25810','TPS25820'];
const results=await Promise.allSettled(words.map(async wd=>({wd,items:await eda.lib_Device.search(wd,undefined,undefined,undefined,4,1)})));
return {success:results.some(x=>x.status==='fulfilled'&&x.value.items.length),results};
