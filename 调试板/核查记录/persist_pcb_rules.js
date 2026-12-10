// 仅由主代理通过 CLI invoke 执行；本文件生成阶段未调用 EDA。
const clone = x => JSON.parse(JSON.stringify(x));
const assert = (v, m) => { if (!v) throw new Error(m); };
const beforeConfig = await eda.pcb_Drc.getCurrentRuleConfiguration();
const beforeRules = await eda.pcb_Drc.getNetRules();
assert(beforeConfig?.config && Array.isArray(beforeRules), '读取原规则失败');
const config = clone(beforeConfig.config), rules = clone(beforeRules);
const tracks = config.Physics?.Track, diffs = config.Physics?.['Differential Pair'];
assert(tracks?.copperThickness1oz?.form?.data?.['1'] && diffs?.differentialPair?.form?.strokeWidthTables?.data?.['1'], '现规则schema不匹配');
const trackSpec = {USB90:[.127,.39,2.54], ETH100:[.127,.27,2.54], POWER_INPUT:[.2032,1.524,2.54], POWER_PORTS:[.2032,1.016,2.54], SWITCHING:[.2032,1.016,2.54]};
for (const [name, values] of Object.entries(trackSpec)) {
  assert(!tracks[name], '同名Track已存在，请先人工核对: '+name);
  const rule=clone(tracks.copperThickness1oz); rule.editName=name; rule.isSetDefault=false;
  for (const row of Object.values(rule.form.data)) Object.assign(row,{minValue:values[0],defaultValue:values[1],maxValue:values[2]});
  tracks[name]=rule;
}
for (const [name,width] of [['USB90',.39],['ETH100',.27]]) {
  assert(!diffs[name], '同名差分规则已存在，请先核对: '+name);
  const rule=clone(diffs.differentialPair); rule.editName=name; rule.isSetDefault=false;
  for(const row of Object.values(rule.form.strokeWidthTables.data)) Object.assign(row,{minValue:.127,defaultValue:width,maxValue:2.54});
  for(const row of Object.values(rule.form.diffPairSpacingTables.data)) Object.assign(row,{minValue:.1524,defaultValue:.1524});
  rule.form.toleranceUnit='mm'; rule.form.differentailPairLenTolerMax=.254; diffs[name]=rule;
}
const groups={
 USB90:['USB_UP_DP','USB_UP_DM','HUB_DN1_DP','HUB_DN1_DM','HUB_DN2_DP','HUB_DN2_DM','HUB_DN3_DP','HUB_DN3_DM'],
 ETH100:['CH_TXP','CH_TXN','CH_RXP','CH_RXN','TXP','TXN','RXP','RXN','W_RXP_AC','W_RXN_AC'],
 POWER_INPUT:['DC_IN','USB_5V'],
 POWER_PORTS:['USB1_5V','USB2_5V','PRE_3V3','HUB_3V3','_3V3'],
 SWITCHING:['USB_SW','BUCK_SW']
};
const wanted=new Map(Object.entries(groups).flatMap(([g,nets])=>nets.map(n=>[n,g])));
const seen=new Set();
function apply(net){
 const g=wanted.get(net.name); if(!g)return;
 assert(Object.hasOwn(net,'Track'),'无Track字段: '+net.name); net.Track=g;
 if(g==='USB90'||g==='ETH100'){ assert(Object.hasOwn(net,'Differential Pair'),'无差分字段，须先创建差分对: '+net.name); net['Differential Pair']=g; }
 seen.add(net.name);
}
for(const entry of rules){
 if(entry.type==='netClass'){
  assert(Array.isArray(entry.sub),'网络类无sub'); entry.sub.forEach(apply);
  const memberGroups=new Set(entry.sub.map(n=>wanted.get(n.name)||null));
  // 混合类别不能以单一类规则表达，必须先拆分类，避免后续同步丢失成员规则。
  assert(memberGroups.size===1 || !entry.sub.some(n=>wanted.has(n.name)), '目标网络属于混合网络类，先拆分: '+entry.name);
  if(memberGroups.size===1){const g=[...memberGroups][0];if(g){entry.Track=g;if(g==='USB90'||g==='ETH100')entry['Differential Pair']=g;}}
 } else apply(entry);
}
assert([...wanted.keys()].every(n=>seen.has(n)), '目标网络缺失: '+[...wanted.keys()].filter(n=>!seen.has(n)).join(','));
assert(await eda.pcb_Drc.overwriteCurrentRuleConfiguration(config)===true,'配置写入失败');
assert(await eda.pcb_Drc.overwriteNetRules(rules)===true,'网络规则写入失败');
async function verify(){
 const current=await eda.pcb_Drc.getCurrentRuleConfiguration(), actual=await eda.pcb_Drc.getNetRules();
 assert(current?.config && Array.isArray(actual),'复读失败');
 for(const n of Object.keys(trackSpec)) assert(JSON.stringify(current.config.Physics.Track[n])===JSON.stringify(tracks[n]),'Track复读不一致: '+n);
 for(const n of ['USB90','ETH100']) assert(JSON.stringify(current.config.Physics['Differential Pair'][n])===JSON.stringify(diffs[n]),'差分规则复读不一致: '+n);
 const flat=actual.flatMap(e=>e.type==='netClass'?[e,...e.sub]:[e]);
 for(const [net,g] of wanted){const matches=flat.filter(e=>e.type!=='netClass'&&e.name===net);assert(matches.length===1&&matches[0].Track===g,'Track绑定复读失败: '+net);if(g==='USB90'||g==='ETH100')assert(matches[0]['Differential Pair']===g,'差分绑定失败: '+net);}
 assert(actual.length===beforeRules.length,'顶层规则条目数改变');
 return {config:current,rules:actual};
}
await verify(); assert(await eda.pcb_Document.save()===true,'PCB保存失败');
const after=await verify();
return {success:true,beforeConfig,beforeRules,after,targets:Object.fromEntries(wanted)};
