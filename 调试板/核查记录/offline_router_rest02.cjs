'use strict';
// 仅离线读取已导出模型；不连接EDA，不修改安装文件，不自动导回。
const fs=require('node:fs'), path=require('node:path'), crypto=require('node:crypto');
const {Worker}=require('node:worker_threads');
const ROOT=__dirname, MIL=1/.0254;
const workerPath='C:/Program Files/lceda-pro/resources/app/assets/pro-api/0.3.99.0eaabe05/autoroute-worker.js';
const read=n=>JSON.parse(fs.readFileSync(path.join(ROOT,n),'utf8').replace(/^\uFEFF/,''));
const write=(n,d)=>fs.writeFileSync(path.join(ROOT,n),JSON.stringify(d,null,2));
const exp=read('isolated_critical_model02.json'), plan=read('PCB布局建议.json');
const lib=read('footprint_geometry.json');
if(!lib.ok||!lib.value.success)throw Error('Existing geometry evidence failed');
const extra=plan.geometryAuthority.additionalQueryEvidence;
if(!extra.ok||!extra.value.success)throw Error('Additional geometry evidence failed');
const geometries=new Map([...lib.value.results,...extra.value.results].filter(r=>r.status==='fulfilled').map(r=>[r.value.geometry.uuid,r.value.geometry]));
const planByDes=new Map(plan.placements.map(p=>[p.designator,p]));
const transform=(v,c)=>{const r=c.rotation*Math.PI/180;return[(c.location[0]+v[0]*Math.cos(r)-v[1]*Math.sin(r))*MIL,(c.location[1]+v[0]*Math.sin(r)+v[1]*Math.cos(r))*MIL]};
let pads=[], componentCount=0, missing=[];
for(const [des,c] of Object.entries(exp.components)){
 const fp=exp.footprints[c.footprint];if(!fp)throw Error('Export footprint absent '+des);
 const pp=planByDes.get(des),g=pp&&geometries.get(pp.footprintUuid);
 if(des!=='eFREEPADCOMPONENT'&&!g){missing.push(des);continue;}
 if(g)componentCount++;
 for(const [id,p]of Object.entries(fp.pads)){
  const number=String(p.number),geo=g&&g.pads.find(q=>String(q.padNumber)===number),[x,y]=transform(p.location,c);
  if(g&&!geo)throw Error('Pad mismatch '+des+'.'+number);
  const pad={id:des+':'+id,comp:des,num:number,x,y,rot:((geo?.rotation||0)+c.rotation)%360,layer:p.layers.length>1?12:p.layers[0],net:c.nets[id]||'',shape:geo?.shape==='RECT'?'RECT':'OVAL',w:geo?.width||(p.diameter*MIL),h:geo?.height||(p.diameter*MIL),plated:geo?.plated??false};
  if(!geo){pad.hole={w:p.diameter*MIL,h:p.diameter*MIL,rot:0};}
  else if(geo.holeType==='ROUND')pad.hole={w:geo.holeDiameter,h:geo.holeDiameter,rot:pad.rot};
  else if(geo.holeType==='SLOT')pad.hole={w:geo.slotSize.length,h:geo.slotSize.width,rot:pad.rot};
  if(geo?.shape==='POLYGON'){
   // 导出点若含弧，拒绝把弧误当直线；当前Type-C多边形均直线。
   if(p.path.some(q=>q.length>2))throw Error('Unsupported polygon arc '+pad.id);
   pad.poly=p.path.map(q=>transform(q,c));
  }
  pads.push(pad);
 }
}
if(missing.length)throw Error('Unmapped components '+missing.join(','));
if(pads.length!==464||componentCount!==108)throw Error('Unexpected snapshot '+componentCount+' components '+pads.length+' pads');
const pairs=exp.classes.differentialPairClasses;
const pairFor=new Map;for(const[name,[p,n]]of Object.entries(pairs)){pairFor.set(p,{pair:name,positive:true});pairFor.set(n,{pair:name,positive:false});}
const outline=exp.boardOutline.path.map(p=>p.map(v=>v*MIL));
const board={outline,canvasUnit:'mil',layers:exp.layers.map(l=>({id:l.layerID,name:l.name,type:'SIGNAL'})),pads,nets:exp.nets.map(n=>({name:n.net,...pairFor.get(n.net)})),rules:{source_unit:'mm->mil'},regions:exp.prohibitedRegions.flatMap((r,i)=>r.layers.map(layer=>({id:'export-region-'+i+'-'+layer,layer,prohibit:['TRACK','VIA'],poly:r.path.map(p=>p.map(v=>v*MIL))}))),fills:[],pours:[],planes:[],lines:[],vias:[],cutouts:[]};
board.tracks=exp.tracks.flatMap((t,i)=>t.path.slice(1).map((p,k)=>({id:'fixed-'+i+'-'+k,net:t.net,layer:t.layer,w:t.width*MIL,x1:t.path[k][0]*MIL,y1:t.path[k][1]*MIL,x2:p[0]*MIL,y2:p[1]*MIL})));board.vias=exp.vias.map((v,i)=>({id:'fixed-via-'+i,net:v.net,x:v.location[0]*MIL,y:v.location[1]*MIL,d:v.size[0]*MIL,h:v.size[1]*MIL}));
const startText=fs.readFileSync(path.join(ROOT,'start_pcb_route_explicit.js'),'utf8').replace(/^\uFEFF/,'');
const config=JSON.parse(startText.match(/^const engineConfig=(\{.*\});/m)[1]);
config.pours=[];config.ground={};config.keepExisting=true;for(const c of config.classes)c.neck=Math.max(5,c.neck||5);config.classes.push({name:'SIGNAL',nets:['*'],width:8,neck:5}); for(const pc of config.pairClasses)pc.layers=[1,2];config.pair.twist=true;
// 首次只验证9组差分对，未参与网络仍保留为异网障碍，不能作为已布通全板。
config.rules.via={d:24.02,h:12.01};config.skipPairs=['*'];config.skipNets=[...pairFor.keys(),'GND'];
const stamp={sourceExportSha256:crypto.createHash('sha256').update(fs.readFileSync(path.join(ROOT,'isolated_critical_model02.json'))).digest('hex'),workerPath,workerSha256:crypto.createHash('sha256').update(fs.readFileSync(workerPath)).digest('hex'),components:componentCount,pads:pads.length,uniqueCompNames:new Set(pads.map(p=>p.comp)).size,emptyCompPads:pads.filter(p=>!p.comp).length,scope:'9 differential pairs; offline prototype; not official public CLI model input; no EDA access',units:'mil',schemaDefs:Object.keys(JSON.parse(fs.readFileSync(workerPath.replace('.js','.schema.json'),'utf8')).$defs||{}).length};
write('offline_router_rest02_input.json',{stamp,board,config});
const bridge=`const {parentPort,workerData}=require('node:worker_threads');globalThis.self={postMessage:m=>parentPort.postMessage(m),addEventListener:(t,f)=>{if(t==='message')parentPort.on('message',data=>f({data}));}};require(workerData.workerPath);`;
const thread=new Worker(bridge,{eval:true,workerData:{workerPath}});
let log=[],finished=false;
const hard=setTimeout(()=>{if(!finished){finished=true;write('offline_router_rest02_result.json',{stamp,success:false,error:'OFFLINE_HARD_TIMEOUT',logs:log});thread.terminate();process.exitCode=2;}},240000);
thread.on('message',m=>{
 if(m.type==='ready')thread.postMessage({type:'run',protocol:1,jobId:'offline-probe',board,config,softLimitSeconds:180,logFlushIntervalMs:500});
 if(m.type==='log'){log.push(...m.lines);console.log(m.lines.slice(-1)[0]);}
 if(m.type==='result'){
  finished=true;clearTimeout(hard);const routes=m.routes;
  // 原生导回格式依据当前安装版本的公开import入口消费者；尚未在EDA验证。
  const traces=routes.segs.map((s,i)=>({id:'offline-trace-'+i,net:s.net,layer:s.layer,width:s.w/MIL,path:[[s.x1/MIL,s.y1/MIL],[s.x2/MIL,s.y2/MIL]]}));
  const vias=routes.vias.map((v,i)=>({id:'offline-via-'+i,net:v.net,location:[v.x/MIL,v.y/MIL],size:[v.d/MIL,v.h/MIL]}));
  const native={traces,vias,finish:true,isConfirm:true,progress:1,stage:0,routabitity:0,time:String(routes.report?.seconds||0)};
  write('offline_router_rest02_result.json',{stamp,success:true,routes,logs:log,warning:'离线算法结果未经EDA导入/DRC；不得将skip网络视为已完成。'});
  write('offline_router_rest02_import_candidate.json',native);
  console.log(JSON.stringify({success:true,segs:routes.segs.length,vias:routes.vias.length,report:routes.report}));thread.terminate();
 }
 if(m.type==='error'||m.type==='canceled'){finished=true;clearTimeout(hard);write('offline_router_rest02_result.json',{stamp,success:false,message:m,logs:log});console.log(JSON.stringify(m));thread.terminate();process.exitCode=1;}
});
thread.on('error',e=>{finished=true;clearTimeout(hard);write('offline_router_rest02_result.json',{stamp,success:false,error:String(e),logs:log});console.error(e);process.exitCode=1;});
