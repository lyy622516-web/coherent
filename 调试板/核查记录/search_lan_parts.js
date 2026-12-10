const words=['0603WAF499JT5E','0603WAF3300T5E','0603WAF100JT5E','GRM188R71H682KA01D','CL10B103KB8NNNC','CL10B223KB8NNNC','BLM18AG601SN1D','USBLC6-2SC6','SWPA8040S100MT'];
const results=await Promise.allSettled(words.map(async wd=>({wd,items:await eda.lib_Device.search(wd,undefined,undefined,undefined,2,1)})));
return {success:results.some(x=>x.status==='fulfilled'&&x.value.items.length),results};
