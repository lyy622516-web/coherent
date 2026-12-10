const items=[{"designator": "U3", "symbol": "6808a5ce54686c3f", "mapping": {"NC": "SLP#"}}, {"designator": "U6", "symbol": "5b730954ac3e2d81", "mapping": {"RSET": "RESET", "TXPCS": "TCPCS"}}, {"designator": "U2", "symbol": "6550c26749b0d4ef", "mapping": {"BP/FB": "BP"}}];

const info=await eda.dmt_Project.getCurrentProjectInfo();if(info?.uuid!=='f1467b23d936ce61a8db456c3aadad78ed15b13ff1683baed4886a4b7f9dde82')throw new Error('当前工程不匹配');
const results=[];
for(const item of items){const source=await eda.lib_Symbol.getDocumentSource(item.symbol,'project');if(typeof source!=='string'||!source.length)throw new Error('项目符号读取失败:'+item.designator);
 let changes=0;const lines=source.split('\n').map(line=>{const i=line.indexOf('||');if(i<0)return line;let payload=line.slice(i+2).trim();if(payload.endsWith('|'))payload=payload.slice(0,-1);let d;try{d=JSON.parse(payload);}catch{return line;}if(d&&d.key==='Pin Name'&&Object.hasOwn(item.mapping,d.value)){d.value=item.mapping[d.value];changes++;return line.slice(0,i+2)+JSON.stringify(d)+'|';}return line;});
 if(changes!==Object.keys(item.mapping).length)throw new Error('符号修改数量不符:'+item.designator+':'+changes);
 const updated=await eda.lib_Symbol.updateDocumentSource(item.symbol,'project',lines.join('\n'));if(updated!==true)throw new Error('符号更新失败:'+item.designator);
 const geometry=await eda.lib_Symbol.getGeometry(item.symbol,'project');if(!geometry)throw new Error('符号回读失败');
 results.push({designator:item.designator,changes,pins:geometry.pins.map(x=>({number:x.pinNumber,name:x.pinName}))});
}
const p=await eda.sch_SourceDocument.waitForPersistReady({projectId:info.uuid,timeoutMs:30000});if(!p.ok)throw new Error(JSON.stringify(p));return {success:true,results,persist:p};
