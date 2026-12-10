const ids=['C5175205','C725944','C318884','C23179','C173229','C7519'];
const results=await Promise.allSettled(ids.map(async id=>{const device=await eda.lib_Device.getByLcscIds(id);if(!device?.uuid)throw new Error('无器件:'+id);const geometry=await eda.lib_Symbol.getGeometry(device.symbol.uuid,device.symbol.libraryUuid);if(!geometry)throw new Error('无符号:'+id);return {id,device,geometry};}));
return {success:results.every(r=>r.status==='fulfilled'),results};
