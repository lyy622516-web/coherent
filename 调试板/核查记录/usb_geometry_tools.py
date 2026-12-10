import json,math,heapq,time
from pathlib import Path
import numpy as np
from shapely.geometry import Point,LineString,Polygon,box
from shapely.affinity import rotate,translate
from shapely.ops import unary_union
from shapely import intersects_xy
B=Path(__file__).parent
C=.1524;M=.0254
class Model:
 def __init__(self,d):
  self.d=d;b=json.loads((B/'offline_router_input.json').read_text(encoding='utf-8'))['board'];self.pads=[]
  for p in b['pads']:
   w,h=p['w']*M,p['h']*M;s=p.get('shape')
   if s=='POLYGON' and p.get('poly'):g=Polygon([(v[0]*M,v[1]*M) for v in p['poly']])
   else:
    if s in ['ELLIPSE','CIRCLE']:g=Point(0,0).buffer(min(w,h)/2)
    elif s=='OVAL':g=LineString([(-(w-h)/2,0),((w-h)/2,0)]).buffer(h/2) if w>=h else LineString([(0,-(h-w)/2),(0,(h-w)/2)]).buffer(w/2)
    else:g=box(-w/2,-h/2,w/2,h/2)
    g=translate(rotate(g,p.get('rot',0),origin=(0,0)),p['x']*M,p['y']*M)
   self.pads.append((p['comp']+'.'+str(p['num']),p.get('net',''),{1,2} if p.get('hole') or p.get('layer')==12 else {p['layer']},g,'pad'))
  self.regions=[Polygon([(v[0]*M,v[1]*M) for v in r['poly']]) for r in b['regions']]
 def features(self):
  return [(t['id'],t['net'],{t['layer']},LineString(t['path']).buffer(t['width_mm']/2),'trace') for t in self.d['traces']]+[(v['id'],v['net'],{1,2},Point(v['x_mm'],v['y_mm']).buffer(v['diameter_mm']/2),'via') for v in self.d['vias']]
 def obs(self,n,l):return unary_union([g for _,net,ls,g,_ in self.features()+self.pads if net!=n and l in ls]+self.regions)
 def trace(self,n,l,path,w=.15):
  if LineString(path).buffer(w/2).distance(self.obs(n,l))<C-1e-8:return False
  self.d['traces'].append(dict(id='rev'+str(len(self.d['traces'])),net=n,layer=l,path=path,width_mm=w,role='revised_local_escape'));return True
 def via(self,n,pt):
  if any(Point(pt).buffer(.305).distance(self.obs(n,l))<C-1e-8 for l in [1,2]):return False
  self.d['vias'].append(dict(id='revvia'+str(len(self.d['vias'])),net=n,x_mm=pt[0],y_mm=pt[1],diameter_mm=.61,drill_mm=.305,role='revised_local_escape'));return True
 def route(self,n,s,t,margin=4,w=.15):
  tm=time.time();step=.1;lo=[min(s[i],t[i])-margin for i in [0,1]];hi=[max(s[i],t[i])+margin for i in [0,1]];xs=np.arange(lo[0],hi[0]+step,step);ys=np.arange(lo[1],hi[1]+step,step);xx,yy=np.meshgrid(xs,ys);mask=[];vm=[]
  for l in [1,2]:
   o=self.obs(n,l);mask.append(intersects_xy(o.buffer(C+w/2+.015),xx,yy));vm.append(intersects_xy(o.buffer(C+.305+.015),xx,yy))
  def grid(p):return (p[2]-1,int(round((p[1]-lo[1])/step)),int(round((p[0]-lo[0])/step)))
  a,b=grid(s),grid(t)
  if mask[a[0]][a[1],a[2]] or mask[b[0]][b[1],b[2]]:return False
  cost={a:0};prev={};q=[(0,a)];found=False
  while q and time.time()-tm<25:
   _,v=heapq.heappop(q)
   if v==b:found=True;break
   l,y,x=v
   for dx,dy in [(1,0),(-1,0),(0,1),(0,-1),(1,1),(1,-1),(-1,1),(-1,-1),(0,0)]:
    z=(1-l,y,x) if (dx,dy)==(0,0) else (l,y+dy,x+dx);ll,y2,x2=z
    if not(0<=y2<len(ys) and 0<=x2<len(xs)) or mask[ll][y2,x2]:continue
    if ll!=l:
     if vm[0][y,x] or vm[1][y,x]:continue
     c=3
    else:
     if dx and dy and (mask[l][y,x2] or mask[l][y2,x]):continue
     c=step*math.hypot(dx,dy)
    nc=cost[v]+c
    if nc<cost.get(z,1e99):cost[z]=nc;prev[z]=v;heapq.heappush(q,(nc+step*math.hypot(z[1]-b[1],z[2]-b[2]),z))
  if not found:return False
  ps=[b]
  while ps[-1]!=a:ps.append(prev[ps[-1]])
  ps.reverse();segs=[];run=[[s[0],s[1]]];l=s[2];vp=[]
  for ll,y,x in ps:
   pt=[float(xs[x]),float(ys[y])]
   if ll+1!=l:
    if len(run)>1:segs.append((l,run))
    vp.append(pt);run=[pt];l=ll+1
   elif math.dist(run[-1],pt)>1e-8:run.append(pt)
  run.append([t[0],t[1]]);segs.append((l,run));nt,nv=len(self.d['traces']),len(self.d['vias']);ok=True
  for pt in vp:
   if not self.via(n,pt):ok=False;break
  for l,ps in segs:
   simp=[]
   for pt in ps:
    if simp and math.dist(simp[-1],pt)<1e-9:continue
    if len(simp)>=2 and abs((simp[-1][0]-simp[-2][0])*(pt[1]-simp[-1][1])-(simp[-1][1]-simp[-2][1])*(pt[0]-simp[-1][0]))<1e-9:simp[-1]=pt
    else:simp.append(pt)
   if len(simp)>1 and not self.trace(n,l,simp,w):ok=False;break
  if not ok:self.d['traces']=self.d['traces'][:nt];self.d['vias']=self.d['vias'][:nv]
  return ok
 def validate(self):
  fs=self.features();viol=[];mingap=999
  for i,(id,n,l,g,k) in enumerate(fs):
   for id2,n2,l2,g2,k2 in fs[i+1:]+self.pads:
    if n!=n2 and l&l2:
     dist=g.distance(g2);mingap=min(mingap,dist)
     if dist<C-1e-8:viol.append(dict(a=id,b=id2,clearance_mm=dist))
   for j,r in enumerate(self.regions):
    if g.distance(r)<C-1e-8:viol.append(dict(a=id,b='region'+str(j),clearance_mm=g.distance(r)))
   if not box(.3,.3,99.7,79.7).covers(g):viol.append(dict(a=id,b='board_margin'))
  conn=[]
  for n in sorted(set(t['net'] for t in self.d['traces'])):
   f=[x for x in self.pads+fs if x[1]==n];par=list(range(len(f)))
   def root(i):
    while par[i]!=i:par[i]=par[par[i]];i=par[i]
    return i
   for i in range(len(f)):
    for j in range(i):
     if f[i][2]&f[j][2] and f[i][3].distance(f[j][3])<.00002:par[root(i)]=root(j)
   groups={}
   for i,a in enumerate(f):
    if a[4]=='pad':groups.setdefault(root(i),[]).append(a[0])
   conn.append(dict(net=n,padGroups=list(groups.values()),allPadsConnected=len(groups)==1))
  self.d['checks']['foreignAcceptedTraceClearanceViolations']=viol;self.d['checks']['minimumForeignCopperClearance_mm']=mingap;self.d['checks']['netConnectivity']=conn
  return dict(violations=len(viol),minimumClearance=mingap,connected=sum(a['allPadsConnected'] for a in conn),nets=len(conn))

 def graph(self,net,barrel=1.6):
  import networkx as nx
  from shapely.ops import nearest_points
  ts=[t for t in self.d['traces'] if t['net']==net];ls=[LineString(t['path']) for t in ts];cuts=[{0.,l.length} for l in ls];links=[];G=nx.Graph()
  for i,l in enumerate(ls):
   for j in range(i):
    if ts[i]['layer']!=ts[j]['layer'] or l.distance(ls[j])>(ts[i]['width_mm']+ts[j]['width_mm'])/2+1e-7:continue
    cross=l.intersection(ls[j]);pts=[]
    if cross.is_empty:pts=[nearest_points(l,ls[j])]
    elif cross.geom_type=='Point':pts=[(cross,cross)]
    elif cross.geom_type=='MultiPoint':pts=[(v,v) for v in cross.geoms]
    elif cross.geom_type=='LineString':pts=[(Point(cross.coords[0]),Point(cross.coords[0])),(Point(cross.coords[-1]),Point(cross.coords[-1]))]
    else:pts=[nearest_points(l,ls[j])]
    for a,b in pts:
     u,v=l.project(a),ls[j].project(b);cuts[i].add(u);cuts[j].add(v);links.append(((i,u),(j,v),a.distance(b),'join',ts[i]['layer'],[list(a.coords)[0],list(b.coords)[0]]))
  for id,n,layer,g,k in self.pads+self.features():
   if n!=net or k=='trace':continue
   xy=g.centroid
   if k=='via':
    v=next(v for v in self.d['vias'] if v['id']==id);xy=Point(v['x_mm'],v['y_mm']);G.add_edge((id,1),(id,2),weight=barrel,kind='barrel',via=id)
   else:G.add_node(id)
   for i,l in enumerate(ls):
    if ts[i]['layer'] in layer and g.distance(l)<=ts[i]['width_mm']/2+1e-7:
     z=l.project(xy);cuts[i].add(z);links.append(((id,ts[i]['layer']) if k=='via' else id,(i,z),xy.distance(l.interpolate(z)),k,ts[i]['layer'],[list(xy.coords)[0],list(l.interpolate(z).coords)[0]]))
  for i,cs in enumerate(cuts):
   ps=sorted(cs)
   for u,v in zip(ps,ps[1:]):G.add_edge((i,u),(i,v),weight=v-u,kind='trace',traceIndex=i,u=u,v=v)
  for u,v,w,k,l,xy in links:G.add_edge(u,v,weight=w,kind=k,layer=l,xy=xy)
  vs=[(v['id'],Point(v['x_mm'],v['y_mm'])) for v in self.d['vias'] if v['net']==net]
  for id,n,ls0,g,k in self.pads:
   if n!=net:continue
   for vid,v in vs:
    if g.distance(v)<=.305+1e-7:
     for lay in ls0:G.add_edge(id,(vid,lay),weight=g.centroid.distance(v),kind='pad',layer=lay,xy=[list(g.centroid.coords)[0],list(v.coords)[0]])
  return G,ts,ls
 def lengths(self,net,start,ends,barrel=0,details=False):
  import networkx as nx
  G,_,_=self.graph(net,barrel);out={}
  for e in ends:
   try:
    ps=nx.shortest_path(G,start,e,weight='weight');edges=[G[u][v] for u,v in zip(ps,ps[1:])];total=sum(x['weight'] for x in edges);cnt=sum(x['kind']=='barrel' for x in edges)
    out[e]=dict(totalLength_mm=total,planarLength_mm=total-cnt*barrel,viaTransitions=cnt,barrelLength_mm=cnt*barrel) if details else total
   except nx.NetworkXNoPath:out[e]=None
  return out
 def prune(self,sources):
  import networkx as nx
  from shapely.ops import substring
  new=[];vs=set();report=[]
  for net,src in sources.items():
   G,ts,ls=self.graph(net,1.6);keep=set()
   for id,n,l,g,k in self.pads:
    if n!=net:continue
    ps=nx.shortest_path(G,src,id,weight='weight')
    for u,v in zip(ps,ps[1:]):keep.add(frozenset([u,v]))
   for e in keep:
    u,v=tuple(e);info=G[u][v];k=info['kind']
    if k=='barrel':vs.add(info['via'])
    elif k=='trace':
     i=info['traceIndex'];g=substring(ls[i],info['u'],info['v'])
     if g.length>1e-8:new.append(dict(id='clean'+str(len(new)),net=net,layer=ts[i]['layer'],path=[list(q) for q in g.coords],width_mm=ts[i]['width_mm'],role=ts[i].get('role','cleaned_trace'),sourceTraceId=ts[i]['id']))
    elif k in ['join','via'] and info['weight']>.00001:new.append(dict(id='clean'+str(len(new)),net=net,layer=info['layer'],path=[list(q) for q in info['xy']],width_mm=.15,role='retained_copper_junction'))
   report.append(dict(net=net,originalTraceCount=len(ts),requiredPadCount=sum(a[1]==net for a in self.pads)))
  self.d['traces']=new;self.d['vias']=[v for v in self.d['vias'] if v['id'] in vs];return report
