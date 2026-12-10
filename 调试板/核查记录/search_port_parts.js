const words=['TPS25821DSSR','SN74LVC1G04DBVR','0603WAF1332T5E','RT0603BRD07100KL','GRM1885C1H750JA01D','SWPA6045S100MT','EEE-1AA151WP','2N7002'];
const results=await Promise.allSettled(words.map(async wd=>({wd,items:await eda.lib_Device.search(wd,undefined,undefined,undefined,3,1)})));
return {success:results.some(x=>x.status==='fulfilled'&&x.value.items.length),results};
