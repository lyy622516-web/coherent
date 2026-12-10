const words=['12MHz 12pF','32MHz 12pF','20pF','1uF 0603','2.2uF 0603','5.1k 0603','DC-005C-20A','HR911105A'];
const results=await Promise.allSettled(words.map(async wd=>({wd,items:await eda.lib_Device.search(wd,undefined,undefined,undefined,8,1)})));
return {success:results.some(x=>x.status==='fulfilled'&&x.value.items.length),results};
