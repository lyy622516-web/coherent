const ids=['C253774','C712874','C6204094','C15849','C23630','C269716','C84007','C12074'];
const results=await Promise.allSettled(ids.map(async id=>{const device=await eda.lib_Device.getByLcscIds(id);if(!device?.uuid)throw new Error('无器件:'+id);return {id,device,geometry:await eda.lib_Symbol.getGeometry(device.symbol.uuid,device.symbol.libraryUuid)};}));
return {success:results.every(r=>r.status==='fulfilled'&&r.value.geometry),results};
