
import json,math,heapq,pathlib,copy
from shapely.geometry import Point,LineString
from shapely.ops import unary_union
R=pathlib.Path(__file__).parent
r=json.loads((R/'W5500关键走线候选.json').read_text(encoding='utf-8'))
ns={'__file__':str(R/'W_MDI路线规划.py')};exec((R/'W_MDI路线规划.py').read_text(encoding='utf-8').split('# FFC四针先直出')[0],ns)
ns['tracks']=r['tracks'];ns['vias']=r['vias'];tracks=r['tracks'];vias=r['vias'];pads=ns['pads']
def key(layer,p):return(layer,round(p[0],7),round(p[1],7))
def lengths(net,source,sink):
 adj={}
 def edge(a,b,w):adj.setdefault(a,[]).append((b,w));adj.setdefault(b,[]).append((a,w))
 for layer in [1,2]:
  lines=[LineString(t['points'])for t in tracks if t['net']==net and t['layer']==layer]
  if not lines:continue
  union=unary_union(lines);parts=list(union.geoms)if hasattr(union,'geoms')else[union]
  for ln in parts:
   ps=list(ln.coords)
   for a,b in zip(ps,ps[1:]):edge(key(layer,a),key(layer,b),math.dist(a,b))
 for v in vias:
  if v['net']==net:edge(key(1,v['point']),key(2,v['point']),1.6)
 # 起止焊盘均真实坐标，过孔焊盘的两层等价。
 for p in pads:
  if p['net']==net and 1 in p['layers'] and 2 in p['layers']:edge(key(1,p['point']),key(2,p['point']),0)
 s=key(1,source);ends={key(1,sink),key(2,sink)};q=[(0,s)];cost={s:0}
 while q:
  d,u=heapq.heappop(q)
  if d!=cost[u]:continue
  if u in ends:return d
  for v,w in adj.get(u,[]):
   nd=d+w
   if nd<cost.get(v,1e10):cost[v]=nd;heapq.heappush(q,(nd,v))
 return None
pad=ns['pad']
targets={'TXP':('P1','J6'),'TXN':('P1','J6'),'RXP':('P1','C80'),'RXN':('P1','C81'),'W_RXP_AC':('C80','J6'),'W_RXN_AC':('C81','J6')}
def all_lengths():return{n:lengths(n,pad(a,n),pad(b,n))for n,(a,b)in targets.items()}
print('before',all_lengths(),flush=True)
tuning=[]
for p,n in [('TXP','TXN'),('RXP','RXN'),('W_RXP_AC','W_RXN_AC')]:
 ls=all_lengths()
 if ls[p]is None or ls[n]is None:continue
 short=p if ls[p]<ls[n]else n;delta=abs(ls[p]-ls[n]);done=delta<=.254
 if done:continue
 # 只在主路径上的宽松直段加一次外凸补偿；用电气最短路径复核，拒绝同网捷径。
 for ti,t in list(enumerate(tracks)):
  if done:break
  if t['net']!=short or t['layer']!=2:continue
  orig=copy.deepcopy(t)
  for si,(a,b)in enumerate(zip(orig['points'],orig['points'][1:])):
   L=math.dist(a,b)
   if L<1.2:continue
   ux,uy=(b[0]-a[0])/L,(b[1]-a[1])/L
   for sign in [1,-1]:
    for frac in [.2,.35,.1]:
     aa=[a[0]+ux*L*frac,a[1]+uy*L*frac];bb=[b[0]-ux*L*frac,b[1]-uy*L*frac];h=delta/2+.00001
     off=[-uy*h*sign,ux*h*sign];bend=[a,aa,[aa[0]+off[0],aa[1]+off[1]],[bb[0]+off[0],bb[1]+off[1]],bb,b]
     tracks.pop(ti);o=ns['obs'](short,orig['width'],2)
     good=not LineString(bend).intersects(o)
     # 补偿段铜不得与同网其余铜搭桥形成短路捷径。
     own=[LineString(z['points']).buffer(z['width']/2)for z in tracks if z['net']==short and z['layer']==2]
     rem=orig['points'][:si+1]+orig['points'][si+2:]
     others=unary_union(own)if own else Point(-100,-100)
     interior=LineString(bend).buffer(orig['width']/2).difference(Point(a).buffer(.55)).difference(Point(b).buffer(.55))
     if interior.intersects(others):good=False
     cand=copy.deepcopy(orig);cand['points']=orig['points'][:si]+bend+orig['points'][si+2:];cand['role']=orig['role']+'_length_tuned';tracks.insert(ti,cand if good else orig)
     if good:
      new=all_lengths();res=abs(new[p]-new[n])if new[p]is not None and new[n]is not None else 1e9
      if res<.2:tuning.append({'net':short,'added_mm':new[short]-ls[short],'mismatch_after_mm':res});done=True;break
     tracks[ti]=copy.deepcopy(orig)
    if done:break
   if done:break

# 调长会替换主干段，真实终端偏置电阻支线必须重新投到新铜，不能留下悬空支线。
for net,ref in [('TXP','R80'),('TXN','R81')]:
 if lengths(net,pad('P1',net),pad(ref,net)) is not None:continue
 from shapely.ops import nearest_points
 tracks[:]=[t for t in tracks if not(t['net']==net and t['role']=='bias_branch')]
 main=unary_union([LineString(t['points'])for t in tracks if t['net']==net and t['layer']==2])
 port=next(v['point']for v in vias if v['net']==net and v['point'][1]>10)
 _,point=nearest_points(Point(port),main);path=ns['route'](port,list(point.coords)[0],net,.15)
 if path:
  a,b=path[-2:];d=math.dist(a,b);path.append([b[0]+.02*(b[0]-a[0])/d,b[1]+.02*(b[1]-a[1])/d])
 if not path or not ns['add'](net,path,.15,2,'bias_branch_reconnected'):raise RuntimeError('bias branch could not be reconnected '+net)
 if lengths(net,pad('P1',net),pad(ref,net)) is None:raise RuntimeError('bias branch still open '+net)
r['branchConnectivity']={n:lengths(n,pad('P1',n),pad(ref,n)) is not None for n,ref in [('TXP','R80'),('TXN','R81'),('RXP','R82'),('RXN','R83')]}
r['tracks']=tracks;r['electricalShortestLengths_mm']=all_lengths();r['lengthTuning']=tuning;r['lengthMismatch_mm']={p:abs(r['electricalShortestLengths_mm'][p]-r['electricalShortestLengths_mm'][n])if r['electricalShortestLengths_mm'][p]is not None and r['electricalShortestLengths_mm'][n]is not None else None for p,n in [('TXP','TXN'),('RXP','RXN'),('W_RXP_AC','W_RXN_AC')]}
r['status']='geometry_candidate_requires_isolated_EDA_DRC';r['acceptedForImport']=False
(R/'W5500关键走线候选.json').write_text(json.dumps(r,ensure_ascii=False,indent=2),encoding='utf-8');print('after',r['electricalShortestLengths_mm'],r['lengthMismatch_mm'],tuning,flush=True)
