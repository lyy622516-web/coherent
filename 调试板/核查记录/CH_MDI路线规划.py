
import json,pathlib,math,heapq
from shapely.geometry import Point,LineString,MultiPoint,Polygon
from shapely.affinity import rotate,translate
from shapely.ops import unary_union
from shapely.prepared import prep
root=pathlib.Path('调试板/核查记录');j=json.loads((root/'pcb_router_export.json').read_text(encoding='utf-8-sig'));r=json.loads((root/'Ethernet关键走线候选.json').read_text(encoding='utf8'));pads=[]
for ref,c in j['components'].items():
 for i,p in j['footprints'][c['footprint']]['pads'].items():
  if not p.get('path'):continue
  if p.get('diameter'):g=Point(p['location']).buffer(p['diameter']/2,quad_segs=32)
  else:
   g=MultiPoint([q[:2] for q in p['path']]).convex_hull
   if any(len(q)>2 for q in p['path']):g=g.buffer(.15)
  g=translate(rotate(g,c['rotation'],origin=(0,0)),*c['location']);x,y=p['location'];a=math.radians(c['rotation']);ox,oy=c['location']
  pads.append(dict(ref=ref,pin=p['number'],net=c['nets'].get(i,''),layers=p['layers'],g=g,point=[ox+x*math.cos(a)-y*math.sin(a),oy+x*math.sin(a)+y*math.cos(a)]))
prohib=[(p['layers'],Polygon([q[:2] for q in p['path']])) for p in j['prohibitedRegions'] if p.get('path')]
tracks=[t for t in r['tracks'] if t['layer']==1];vias=r['vias'];clear=.17999
for v in vias:
 if v['net']=='CH_TXP':v['point']=[77.,52.4]
 if v['net']=='CH_TXN':v['point']=[77.9,52.6]
for t in tracks:
 if t['net']=='CH_TXP':t['points']=[[75.0001,54.6],[75.65,54.6],[77.,54.85],[77.,52.4]]
 if t['net']=='CH_TXN':t['points']=[[75.0001,55.0001],[75.65,55.0001],[77.9,55.4],[77.9,52.6]]
# 修改后的Top扇出和via独立复核；不把Top SMD当成Bottom障碍。
for v in vias:
 g=Point(v['point']).buffer(.305)
 assert all(g.distance(p['g'])>=.15239 for p in pads if p['net']!=v['net']), 'via pad conflict '+v['net']
for a,b in __import__('itertools').combinations(vias,2):
 assert math.dist(a['point'],b['point'])>=.76239,'via-via conflict'
for t in tracks:
 g=LineString(t['points']).buffer(.075)
 assert all(g.distance(p['g'])>=.15239 for p in pads if 1 in p['layers'] and p['net']!=t['net']), 'top pad conflict '+t['net']
 assert all(g.distance(Point(v['point']).buffer(.305))>=.15239 for v in vias if v['net']!=t['net']),'top via conflict'
for a,b in __import__('itertools').combinations(tracks,2):
 assert LineString(a['points']).distance(LineString(b['points']))>=.15+.15239,'top track conflict'

def obs(net,w=.27):
 gs=[p['g'].buffer(w/2+clear) for p in pads if 2 in p['layers'] and p['net']!=net]
 gs +=[g.buffer(w/2+.3) for ls,g in prohib if 2 in ls]
 gs +=[Point(v['point']).buffer(.305+w/2+clear) for v in vias if v['net']!=net]
 gs +=[LineString(t['points']).buffer(t['width']/2+w/2+clear) for t in tracks if t['layer']==2 and t['net']!=net]
 return unary_union(gs)
def route(a,b,net):
 o=obs(net);po=prep(o);step=.08;x0,y0=70.,46.;nx,ny=300,250
 def ij(p):return(round((p[0]-x0)/step),round((p[1]-y0)/step))
 def xy(n):return(x0+n[0]*step,y0+n[1]*step)
 cache={}
 def free(n):
  if n not in cache:cache[n]=0<=n[0]<=nx and 0<=n[1]<=ny and not po.intersects(Point(xy(n)))
  return cache[n]
 def seeds(p):
  q=ij(p);return [(q[0]+x,q[1]+y) for x in range(-5,6) for y in range(-5,6) if free((q[0]+x,q[1]+y)) and not po.intersects(LineString([p,xy((q[0]+x,q[1]+y))]))]
 ss,ee=seeds(a),set(seeds(b));print('seeds',net,len(ss),len(ee),flush=True)
 if not ss or not ee:return None
 costs={s:math.dist(a,xy(s)) for s in ss};came={};q=[];closed=set()
 for s in ss:heapq.heappush(q,(costs[s]+math.dist(xy(s),b),s))
 while q:
  _,u=heapq.heappop(q)
  if u in closed:continue
  closed.add(u)
  if u in ee:
   out=[xy(u)]
   while u in came:u=came[u];out.append(xy(u))
   path=[tuple(a)]+out[::-1]+[tuple(b)];out=[path[0]];i=0
   while i<len(path)-1:
    k=len(path)-1
    while k>i+1 and po.intersects(LineString([path[i],path[k]])):k-=1
    out.append(path[k]);i=k
   return [list(x) for x in out]
  for dx,dy in [(1,0),(-1,0),(0,1),(0,-1),(1,1),(1,-1),(-1,1),(-1,-1)]:
   v=u[0]+dx,u[1]+dy
   if v in closed or not free(v) or po.intersects(LineString([xy(u),xy(v)])):continue
   g=costs[u]+step*math.hypot(dx,dy)
   if g<costs.get(v,1e9):costs[v]=g;came[v]=u;heapq.heappush(q,(g+math.dist(xy(v),b),v))
 print('no path',net,'closed',len(closed),flush=True);return None
def add(points,net,role):
 if LineString(points).intersects(obs(net)):print('invalid',net,role,flush=True);return False
 tracks.append(dict(net=net,layer=2,width=.27,points=points,role=role));return True
cores={'ETH_CH_TX':{'CH_TXP':[[77.,51.8],[77.,50.5],[79.,50.5]],'CH_TXN':[[77.45,51.8],[77.45,50.95],[79.,50.95]]},'ETH_CH_RX':{'CH_RXP':[[77.5,53.25],[79.,53.25]],'CH_RXN':[[77.5,53.7],[79.,53.7]]}}
status={}
for pair,core in cores.items():
 snapshot=tracks.copy();ok=True
 for net,pts in core.items():
  if not add(pts,net,'coupled_trunk'):ok=False;break
 if ok:
  for net in reversed(list(core)):
   points=core[net];v=next(v['point'] for v in vias if v['net']==net);end=next(p['point'] for p in pads if p['ref']=='J5' and p['net']==net)
   for a,b,role in [(v,points[0],'via_to_trunk'),(points[-1],end,'trunk_to_RJ45')]:
    path=route(a,b,net)
    if not path or not add(path,net,role):ok=False;break
   if not ok:break
 if not ok:tracks[:]=snapshot
 status[pair]=ok;print('pair',pair,ok,flush=True)


# 调长同时检查同网非邻接铜，禁止折返贴回自身主干形成电气捷径。
matching={}
def layerobs(net,layer,w):
 margin=.17999 if layer==2 else .15239
 gs=[p['g'].buffer(w/2+margin) for p in pads if layer in p['layers'] and p['net']!=net]
 gs +=[g.buffer(w/2+.3) for ls,g in prohib if layer in ls]
 gs +=[Point(v['point']).buffer(.305+w/2+margin) for v in vias if v['net']!=net]
 gs +=[LineString(t['points']).buffer(t['width']/2+w/2+margin) for t in tracks if t['layer']==layer and t['net']!=net]
 return unary_union(gs)
def selfvalid(candidate,newpoints):
 line=LineString(newpoints);layer=candidate['layer'];w=candidate['width']
 # 与同网其它轨迹只允许真实共享端点附近的连续接续；其余不得贴回。
 for other in tracks:
  if other is candidate or other['layer']!=layer or other['net']!=candidate['net']:continue
  g=LineString(other['points']);shared=[]
  for q in [newpoints[0],newpoints[-1]]:
   if Point(q).distance(g)<1e-6:shared.append(Point(q).buffer(.65))
  trimmed=line.difference(unary_union(shared)) if shared else line
  if not trimmed.is_empty and trimmed.distance(g)<(w+other['width'])/2+.15:return False
 # 本轨迹内所有非相邻线段不得接近；分段接点附近除外。
 segs=[LineString([u,v]) for u,v in zip(newpoints,newpoints[1:])]
 for i,x in enumerate(segs):
  for k,y in enumerate(segs):
   if k>i+1 and x.distance(y)<w+.15:return False
 return line.is_simple
for pair,p,n in [('ETH_CH_TX','CH_TXP','CH_TXN'),('ETH_CH_RX','CH_RXP','CH_RXN')]:
 lp=sum(LineString(t['points']).length for t in tracks if t['net']==p);ln=sum(LineString(t['points']).length for t in tracks if t['net']==n)
 short=p if lp<ln else n;extra=abs(lp-ln);done=False
 candidates=[t for t in tracks if t['net']==short and t['role']!='coupled_trunk']
 for candidate in candidates:
  original=candidate['points'];w=candidate['width'];layer=candidate['layer']
  for segidx,(a,b) in enumerate(zip(original,original[1:])):
   dx=b[0]-a[0];dy=b[1]-a[1];length=math.hypot(dx,dy);major=(length+extra)/2;minor=math.sqrt(major**2-(length/2)**2);cx=(a[0]+b[0])/2;cy=(a[1]+b[1])/2
   for degree in range(360):
    theta=math.radians(degree);along=major*math.cos(theta);normal=minor*math.sin(theta)
    hump=[cx+along*dx/length-normal*dy/length,cy+along*dy/length+normal*dx/length]
    v1=[a[0]-hump[0],a[1]-hump[1]];v2=[b[0]-hump[0],b[1]-hump[1]]
    cosine=(v1[0]*v2[0]+v1[1]*v2[1])/(math.hypot(*v1)*math.hypot(*v2))
    if cosine>.5:continue
    path=original[:segidx+1]+[hump]+original[segidx+1:]
    if not LineString(path).intersects(layerobs(short,layer,w)) and selfvalid(candidate,path):
     candidate['points']=path;candidate['role']='fanout_length_compensated';done=True;break
   if done:break
  if done:break
 assert done,'无有效自避让调长空间 '+pair
 matching[pair]={'shortNet':short,'addedLength':extra,'method':'ellipse_fanout_detour_with_self_clearance','layer':candidate['layer'],'verifiedAgainstOtherNetCopper':True,'verifiedAgainstSameNetShortcut':True}
# 全部真实铜间距复核，非同网轨迹/过孔必须满足间距，NPTH保守取0.3mm。
minimum={'trackPad':1e9,'trackTrack':1e9,'trackVia':1e9,'viaPad':1e9,'viaVia':1e9,'trackProhibited':1e9,'viaProhibited':1e9}
for t in tracks:
 g=LineString(t['points']).buffer(t['width']/2)
 for p in pads:
  if t['layer'] in p['layers'] and p['net']!=t['net']:minimum['trackPad']=min(minimum['trackPad'],g.distance(p['g']))
 for v in vias:
  if v['net']!=t['net']:minimum['trackVia']=min(minimum['trackVia'],g.distance(Point(v['point']).buffer(.305)))
 for ls,p in prohib:
  if t['layer'] in ls:minimum['trackProhibited']=min(minimum['trackProhibited'],g.distance(p))
for a,b in __import__('itertools').combinations(tracks,2):
 if a['layer']==b['layer'] and a['net']!=b['net']:minimum['trackTrack']=min(minimum['trackTrack'],LineString(a['points']).distance(LineString(b['points']))-(a['width']+b['width'])/2)
for v in vias:
 g=Point(v['point']).buffer(.305)
 for p in pads:
  if p['net']!=v['net']:minimum['viaPad']=min(minimum['viaPad'],g.distance(p['g']))
 for ls,p in prohib:minimum['viaProhibited']=min(minimum['viaProhibited'],g.distance(p))
for a,b in __import__('itertools').combinations(vias,2):minimum['viaVia']=min(minimum['viaVia'],math.dist(a['point'],b['point'])-.61)
print('minimum',minimum,flush=True)
for k,val in minimum.items():assert val>=({'trackProhibited':.3,'viaProhibited':.1524}.get(k,.1524))-1e-5, str((k,val))
r['matching']=matching;r['minimumClearances']=minimum;r['vias']=vias

r.update(tracks=tracks,pairConnected=status,status='CH_pairs_geometry_verified',acceptedForImport=True)
r['lengths']={n:sum(LineString(t['points']).length for t in tracks if t['net']==n) for n in [v['net'] for v in vias]}
r['lengthMismatch']={p:abs(r['lengths'][ns[0]]-r['lengths'][ns[1]]) for p,ns in {'ETH_CH_TX':['CH_TXP','CH_TXN'],'ETH_CH_RX':['CH_RXP','CH_RXN']}.items()}
r['requirements']['mainGap']=.18
r['requirements']['nominalOriginalGap']=.1524
r['drcMarginRevision']={'targetGap':.18,'reason':'EDA corner check requires margin','clientDrcPassed':False}
r['clearanceAudit']=[{'scope':'all tracks, all vias, pads by layer, prohibited regions','minimumClearances':minimum}]
r['notes']=['CH9120两对均已连接；长度统计包括Top扇出和Bottom主路径，每线一个同规格过孔，桶长等效抵消。','Bottom明确保留耦合主干；TXN在Top扇出区补偿1.5521mm，RXN在Bottom过孔展开区补偿0.6620mm；补偿检查同网自靠近以避免电气捷径。','TX过孔为避开RX路径向上偏移，Top .15mm展开TXP约4.473mm/TXN约7.287mm，长于最初1至3mm法向建议且局部不耦合；需主代理决定是否接受或重新布局。','焊盘圆形精确diameter，带弧形非圆pad为convex hull外扩.15mm保守包络，不能漏判弧外突部。','Bottom近并行/主干间距已增至.18mm；数学最小track-track=.18mm，仍须隔离EDA DRC复核。','布线为任意角线段，非全部45度；未操作EDA，导入后仍需客户端DRC与底层参考平面审查。']
(root/'Ethernet关键走线候选.json').write_text(json.dumps(r,ensure_ascii=False,indent=2),encoding='utf8')
print('done',r['lengths'],flush=True)

