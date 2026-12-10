
import json,math,heapq,pathlib
from shapely.geometry import Point,LineString,MultiPoint,Polygon,box
from shapely.affinity import rotate,translate
from shapely.ops import unary_union,nearest_points
from shapely.prepared import prep
R=pathlib.Path(__file__).parent
j=json.loads((R/'pcb_router_export.json').read_text(encoding='utf-8'))
changes=json.loads((R/'W5500无源对称调整计划.json').read_text(encoding='utf-8'))['changes']
for c in changes:j['components'][c['designator']].update(location=[c['x_mm'],c['y_mm']],rotation=c['rotation'])
pads=[]
for ref,c in j['components'].items():
 for pid,p in j['footprints'][c['footprint']]['pads'].items():
  if not p.get('path'):continue
  g=Point(p['location']).buffer(p['diameter']/2,quad_segs=32) if p.get('diameter') else MultiPoint([q[:2] for q in p['path']]).convex_hull
  if any(len(q)>2 for q in p['path']):g=g.buffer(.15)
  g=translate(rotate(g,c['rotation'],origin=(0,0)),*c['location']);x,y=p['location'];a=math.radians(c['rotation']);ox,oy=c['location']
  pads.append(dict(ref=ref,pin=p['number'],net=c['nets'].get(pid,''),layers=p['layers'],g=g,point=[ox+x*math.cos(a)-y*math.sin(a),oy+x*math.sin(a)+y*math.cos(a)]))
prohib=[(p['layers'],Polygon([q[:2] for q in p['path']])) for p in j['prohibitedRegions'] if p.get('path')]
tracks=[];vias=[];fail=[];clear=.15239

def obs(net,w,layer):
 gs=[p['g'].buffer(w/2+clear) for p in pads if layer in p['layers'] and p['net']!=net]
 gs += [g.buffer(w/2+.04) for ls,g in prohib if layer in ls]
 gs += [Point(v['point']).buffer(.305+w/2+clear) for v in vias if v['net']!=net]
 gs += [LineString(t['points']).buffer(t['width']/2+w/2+clear) for t in tracks if t['layer']==layer and t['net']!=net]
 return unary_union(gs)
def add(net,pts,w=.27,layer=2,role='tail'):
 if LineString(pts).intersects(obs(net,w,layer)):return False
 tracks.append(dict(net=net,points=[list(q) for q in pts],width=w,layer=layer,role=role));return True

def via(net,pt):
 if any(Point(pt).distance(p['g'])<.305+clear-1e-7 for p in pads if p['net']!=net):return False
 if any(Point(pt).distance(g)<.305+.04 for ls,g in prohib):return False
 if any(math.dist(pt,v['point'])<.61+clear for v in vias if v['net']!=net):return False
 if any(Point(pt).distance(LineString(t['points']))<.305+t['width']/2+clear for t in tracks if t['net']!=net):return False
 vias.append(dict(net=net,point=list(pt),diameter=.61,hole=.305));return True

def pad(ref,net):return next(p['point'] for p in pads if p['ref']==ref and p['net']==net)
def route(a,b,net,w=.2,layer=2):
 o=obs(net,w,layer);po=prep(o);step=.1;x0,y0=56.,6.;nx,ny=340,300
 def ij(p):return round((p[0]-x0)/step),round((p[1]-y0)/step)
 def xy(n):return x0+n[0]*step,y0+n[1]*step
 cache={}
 def free(n):
  if n not in cache:cache[n]=0<=n[0]<=nx and 0<=n[1]<=ny and not po.intersects(Point(xy(n)))
  return cache[n]
 def seeds(p):
  q=ij(p);return[(q[0]+dx,q[1]+dy)for dx in range(-4,5)for dy in range(-4,5)if free((q[0]+dx,q[1]+dy))and not po.intersects(LineString([p,xy((q[0]+dx,q[1]+dy))]))]
 ss,ee=seeds(a),set(seeds(b))
 if not ss or not ee:return None
 costs={s:math.dist(a,xy(s))for s in ss};came={};q=[];closed=set()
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
   return out
  for dx,dy in [(1,0),(-1,0),(0,1),(0,-1),(1,1),(1,-1),(-1,1),(-1,-1)]:
   v=u[0]+dx,u[1]+dy
   if v in closed or not free(v)or po.intersects(LineString([xy(u),xy(v)])):continue
   cost=costs[u]+step*math.hypot(dx,dy)
   if cost<costs.get(v,1e9):costs[v]=cost;came[v]=u;heapq.heappush(q,(cost+math.dist(xy(v),b),v))
 return None

# FFC四针先直出，超过接触焊盘后再略展开，交错via行避免0.5mm节距孔相撞。
source={'TXP':(63.475,8.),'TXN':(62.825,7.4),'RXP':(62.175,9.),'RXN':(61.525,7.4)}
for net,pt in source.items():
 a=pad('P1',net);pts=[a,[a[0],6.0],[pt[0],6.5],pt]
 if not via(net,pt)or not add(net,pts,.15,1,'FFC_fanout'):fail.append([net,'FFC fanout'])
# 串联电容两端与终端电阻的外部via均在两同网焊盘之间，避免把via直接塞进0603焊盘。
ports={}
for net,ref,pt in [('TXP','R80',(66,11.5)),('TXN','R81',(64,11.5)),('RXP','C80',(76.8,28.5)),('RXN','C81',(74.8,28.5)),('W_RXP_AC','C80',(76.8,31.5)),('W_RXN_AC','C81',(74.8,31.5))]:
 if not via(net,pt)or not add(net,[pad(ref,net),pt],.15,1,'passive_fanout'):fail.append([net,'passive fanout'])
 ports[net]=pt
for net,ref in [('RXP','R82'),('RXN','R83')]:
 if not add(net,[pad(ref,net),ports[net]],.15,1,'termination_branch'):fail.append([net,'termination branch'])
cores={
 'ETH_W_TX':(['TXP','TXN'],[[63.15,10],[65,12],[71,12],[78,19]],source),
 'ETH_W_RX_RAW':(['RXP','RXN'],[[61.85,10],[61.85,12],[69,19.15],[69,24],[75.8,27]],source),
 'ETH_W_RX_AC':(['W_RXP_AC','W_RXN_AC'],[[75.8,33.5],[78.,31.3],[78.,26],[79,25]],ports)}
status={}
for pair,(nets,center,src)in cores.items():
 before=len(tracks);line=LineString(center);endpoints={};ok=True
 for net,d in zip(nets,[-.2112,.2112]):
  pts=list(line.offset_curve(d,join_style=2).coords)
  if not add(net,pts,.27,2,'coupled_trunk'):
   q=LineString(pts)
   print('COREFAIL',net,'pads',[(p['ref'],p['pin'],round(q.distance(p['g']),3))for p in pads if 2 in p['layers'] and p['net']!=net and q.distance(p['g'])<.28739],'vias',[(v['net'],v['point'])for v in vias if v['net']!=net and q.distance(Point(v['point']))<.59239],'tracks',[(t['net'],t['role'])for t in tracks if t['net']!=net and t['layer']==2 and q.distance(LineString(t['points']))<t['width']/2+.135+.15239],flush=True)
   fail.append([net,'core obstacle']);ok=False
  endpoints[net]=pts
 if not ok:tracks=tracks[:before];status[pair]=False;continue
 for net in nets:
  a=src[net];core=endpoints[net];b=ports[net] if pair=='ETH_W_RX_RAW'else pad('J6',net)
  for u,v,role in [(a,core[0],'source_to_core'),(core[-1],b,'core_to_sink')]:
   pts=route(u,v,net)
   if not pts or not add(net,pts,.2,2,role):fail.append([net,role]);ok=False
  if pair=='ETH_W_TX':
   target=Point(ports[net]);_,v=nearest_points(target,LineString(core));pts=route(ports[net],list(v.coords)[0],net,.15)
   if not pts or not add(net,pts,.15,2,'bias_branch'):fail.append([net,'bias branch']);ok=False
 status[pair]=ok
lengths={n:sum(LineString(t['points']).length for t in tracks if t['net']==n)for n in ports}
result={'status':'candidate_requires_DRC_and_length_matching','acceptedForImport':False,'placementChanges':changes,'tracks':tracks,'vias':vias,'failures':fail,'connectedPairs':status,'lengths_including_branches':lengths,'note':'Shapely conservatively checks pads/holes and candidate copper; not an EDA DRC result.'}
(R/'W5500关键走线候选.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8');print(status,fail,lengths,flush=True)
