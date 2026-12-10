const ids=['C14663','C25804','C1590','C23971','C7666','C2681747','C5187527','C88474','C92402','C165948','C3975120'];
const results=await Promise.allSettled(ids.map(async id=>({id,device:await eda.lib_Device.getByLcscIds(id)})));
return {success:true,results};
