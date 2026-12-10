# USB双层阻抗估算

核查日期：2026-12-08。仅为布线几何起点，未改动PCB。此为自编二维准静态数值估算，不是板厂阻抗承诺、USB眼图或实测TDR结果。

## 可用起点与结论

在**裸铜、FR4 Dk=4.2、铜厚35µm、底层连续地、顶层两条差分线外侧有连续地铜**的假设下，建议交给厂家复核的起点为：

- 单线宽 W=0.39mm（约15.35mil）。
- 两条信号线之间的铜边到铜边间距 S=0.15mm（约5.91mil）。
- 每条外侧信号线到同层地铜的边到边间距 G=0.15mm。
- 差分区总宽为2W+S=0.93mm；含外侧两条间隙为1.23mm。两线之间不放地铜。
- 1.6mm标称板厚按H≈1.53mm净介质厚度估算，结果约**89.9Ω差分**。这是裸铜结果；覆盖阻焊后通常会下降，最终W/S/G必须按厂家的阻焊与实际叠层修正，不能直接声称已达90Ω。

这一尺寸全部高于0.127mm最小间距，1.6mm双层板在几何上可行；没有证据要求为了该阻抗单独改成0.8mm板。芯片及连接器焊盘处需短而对称地收窄/过渡；0.39mm不是可以从所有QFN引脚等宽拉出的线宽。

## 横截面定义

```text
                 空气（本次未计阻焊）
顶层： GND ┃ G ┃ D−，W ┃ S ┃ D+，W ┃ G ┃ GND
                铜厚 t = 0.035mm
       FR4，Dk = 4.2，净介质厚度 H
底层： ━━━━━━━━━━━━━ 连续GND ━━━━━━━━━━━━━
```

顶层地铜在模型中为同电位连续理想导体；实际PCB需要接地过孔把两侧地铜与底层地连接，并避免地铜孤岛、开槽及USB跨地分割。本模型没有评估离散过孔的间距、连接器焊盘、过孔、转弯、颈缩及电源区域对三维场的影响。

## 板厚对比

标称总厚度暂按去掉上下各35µm铜后的净介质H建模；最终以厂家的厚度定义为准。近导体网格2.5µm，Dk=4.2、t=35µm、W/S/G均0.39/0.15/0.15mm：

|标称总板厚|估算H|裸铜Zdiff|
|---|---|---|
|1.6mm|1.53mm|89.94Ω|
|1.0mm|0.93mm|89.72Ω|
|0.8mm|0.73mm|89.39Ω|

同层近侧地回流使本几何的板厚敏感性较小；这些结果不能推广为“所有双层USB线与板厚无关”。

备选窄线：H=1.6mm、W=0.30mm、S=G=0.127mm得约90.72Ω。但两个间距均卡制造下限，蚀刻/阻焊/地铜距离波动更不利，不优先。

## 同叠层100Ω以太网差分起点

保持Dk=4.2、标称1.6mm板厚（净介质H≈1.53mm）、35µm铜，S=G=0.15mm，使用同一裸铜模型、2.5µm近场步长：

|线宽W|裸铜Zdiff|
|---|---|
|0.300mm|96.71Ω|
|0.270mm|99.58Ω|
|0.265mm|100.10Ω|
|0.260mm|100.63Ω|

建议交厂复核起点为**W=0.265mm、S=G=0.15mm**；若布线网格偏好0.01mm步进，可用0.27mm作为接近100Ω的起点。0.30mm约96.7Ω，不是本模型的100Ω中心值。同样未计阻焊；变压器、RJ45和排线段不包含在该均匀PCB截面计算中，仍需厂家按实际叠层修正。

复现调用：`impedance(0.265, 0.15, 0.15, 1.53, res=0.0025)`，函数见下文。

## 计算方法与自检

采用二维有限体积静电场，求解∇·(ε∇φ)=0。差分激励两线为±0.5V，所有地为0V；利用中面对称，只求右半域，奇模中心面φ=0。由场能计算单位长度差分电容Cd，再将全部介质替换为空气得到C0：

```text
Zdiff = 1 / (c × sqrt(Cd × C0))
εeff = Cd / C0
```

模型采用非均匀正交网格，导体为有35µm厚度的矩形，介质/空气界面恰落网格上。导体附近等步长，远处渐粗；默认左右/顶部截断距离为max(4H,4mm)，外边界设0V。长度采用mm仅作几何比例，返回电容为F/m。

此准TEM电容法的理论基础可参阅[NIST准TEM共面线研究](https://www.nist.gov/publications/quasi-tem-characteristic-impedance-micromachined-cmos-coplanar-waveguides)。本次还用[Qucs单根接地共面线解析模型](https://qucs.sourceforge.net/doxygen/0.0.18/qucs-core/cpwline_8cpp_source.html)的零厚度闭式结果作独立交叉检查；未把单线阻抗简单乘2当作差分结果。

自检1：W=0.39/S=G=0.15/H=1.6mm，t=35µm：

|近场步长|Zdiff|
|---|---|
|10µm|89.135Ω|
|5µm|89.694Ω|
|2.5µm|89.942Ω|
|2.5µm，外边界扩至8H|89.942Ω|

5→2.5µm改变0.25Ω，截断外域扩倍改变约0.0001Ω；数值误差已小于当前材料/工艺不确定性，但不能据此宣称实际板精度0.25Ω。

自检2：零厚度单根GCPW，W=0.8/G=0.2/H=1.6mm、Dk=4.2。闭式结果59.484Ω；相同静电算法改为单线对称边界后的2.5µm结果59.226Ω，相差约0.43%。差分求解另检查场能与导体电荷所得电容一致，不能单靠此内部一致性代替独立验证。

## 灵敏度

以下仅逐项改变一项，其余固定W/S/G/H/t/Dk=0.39/0.15/0.15/1.6/0.035/4.2，近场5µm；裸铜：

|改变项|取值|Zdiff约值|
|---|---|---|
|Dk|3.8 / 4.2 / 4.6|93.1 / 89.7 / 86.6Ω|
|W|0.365 / 0.390 / 0.415mm|91.3 / 89.7 / 88.2Ω|
|S|0.127 / 0.150 / 0.175mm|85.8 / 89.7 / 93.4Ω|
|G|0.127 / 0.150 / 0.175mm|88.0 / 89.7 / 91.2Ω|
|成品铜厚t|25 / 35 / 50µm|92.2 / 89.7 / 86.2Ω|

这些不是统计公差叠加或最坏情况区间。阻焊厚度/填隙形状未建模，不能用本表抵消其影响；所谓1oz还需分清基铜和电镀后的成品铜。

## 给板厂的复核输入

建议提出“顶层差分接地共面线90Ω”的要求，同时提供W/S/G起点，要求厂家回传实际可制造几何、阻抗公差及计算叠层。至少明确：

1. 实际板材Dk及对应频率，净介质厚度H与板厚公差。
2. 成品铜厚、蚀刻截面/线宽补偿、两线间距和到地铜间距。
3. 阻焊的Dk、厚度及开窗/覆盖方式。
4. 顶层地铜有效宽度、接地过孔、底层连续性；必要时用差分阻抗测试条/TDR验收。

USB2.0的480Mbps是数据率，不能把240MHz当作信号唯一频率；边沿中的高频成分、损耗和三维不连续仍需另查。二维准静态值只约束均匀走线段。

## 可复现代码

以下为本次运行的Python核心（NumPy 2.4.4、SciPy 1.17.1）。直接在Python运行，不依赖商业求解器。代码仅估算裸铜矩形横截面，固定正厚度H应大于0.30mm；不包含阻焊或高频损耗。

```python
import numpy as np, scipy.sparse as sp
from scipy.sparse.linalg import spsolve
from math import ceil
import json, time
def segment(a,b,step):
 return np.linspace(a,b,max(1,int(ceil((b-a)/step)))+1)
def grow(a,b,step):
 z=[a]; d=step
 while z[-1]+d < b:
  z.append(z[-1]+d); d*=1.13
 if z[-1] < b:z.append(b)
 return np.array(z)
def grid(w,s,g,h,t,res=0.005,extent=4):
 edge=s/2+w+g;lim=max(extent*h,4)
 x=np.unique(np.concatenate([segment(0,s/2,res),segment(s/2,s/2+w,res),segment(s/2+w,edge,res),segment(edge,edge+.25,res),grow(edge+.25,lim,res)]))
 y=np.unique(np.concatenate([-grow(.30,h,res)[::-1],segment(-.30,0,res),segment(0,t,res),segment(t,t+.30,res),grow(t+.30,lim,res)]))
 return x,y
def cap(w,s,g,h,t,er,res=0.005,extent=4):
 x,y=grid(w,s,g,h,t,res,extent);nx=len(x);ny=len(y)
 X,Y=np.meshgrid(x,y);N=nx*ny
 signal=(X>=s/2-1e-10)&(X<=s/2+w+1e-10)&(Y>=-1e-10)&(Y<=t+1e-10)
 copperground=(X>=s/2+w+g-1e-10)&(Y>=-1e-10)&(Y<=t+1e-10)
 fixed=signal|copperground;fixed[0,:]=True;fixed[-1,:]=True;fixed[:,0]=True;fixed[:,-1]=True
 val=np.zeros((ny,nx));val[signal]=.5
 dx=np.diff(x);dy=np.diff(y)
 xface=np.r_[x[0],(x[:-1]+x[1:])/2,x[-1]];yface=np.r_[y[0],(y[:-1]+y[1:])/2,y[-1]]
 wx=np.diff(xface);wy=np.diff(yface)
 dielpart=np.maximum(0,np.minimum(yface[1:],0)-yface[:-1]);dielpart=np.minimum(dielpart,wy)
 gh=((wy+(er-1)*dielpart)[:,None]/dx[None,:])*8.8541878128e-12
 gv=(np.where((y[:-1]+y[1:])/2<0,er,1)[:,None]*wx[None,:]/dy[:,None])*8.8541878128e-12
 idx=np.arange(N).reshape(ny,nx)
 aa=np.r_[idx[:,:-1].ravel(),idx[:-1,:].ravel()]
 bb=np.r_[idx[:,1:].ravel(),idx[1:,:].ravel()]
 gg=np.r_[gh.ravel(),gv.ravel()]
 A=sp.coo_matrix((np.r_[gg,gg,-gg,-gg],(np.r_[aa,bb,aa,bb],np.r_[aa,bb,bb,aa])),shape=(N,N)).tocsr()
 free=np.flatnonzero(~fixed.ravel());fi=np.flatnonzero(fixed.ravel());v=val.ravel()
 v[free]=spsolve(A[free][:,free],-A[free][:,fi]@v[fi])
 # 差分电压为1V；以奇模对称半域的场能计算完整差分电容。
 C=2*np.sum(gg*(v[aa]-v[bb])**2)
 q=np.sum(np.where(signal.ravel()[aa]&(~signal.ravel()[bb]),gg*(v[aa]-v[bb]),0))+np.sum(np.where(signal.ravel()[bb]&(~signal.ravel()[aa]),gg*(v[bb]-v[aa]),0))
 return float(C),float(q),[nx,ny]
def impedance(w,s,g,h,t=.035,er=4.2,res=.005,extent=4):
 C,q,n=cap(w,s,g,h,t,er,res,extent);C0,q0,n0=cap(w,s,g,h,t,1,res,extent)
 return dict(w=w,s=s,g=g,h=h,t=t,er=er,res=res,extent=extent,Zdiff=1/(299792458*np.sqrt(C*C0)),C_pFm=C*1e12,C0_pFm=C0*1e12,eps_eff=C/C0,energy_charge_error=(C/q-1),grid=n)

# 主要几何与板厚对比，单位mm。
for hh in [1.53, 0.93, 0.73]:
    print(json.dumps(impedance(0.39, 0.15, 0.15, hh, res=0.0025)))

# 网格与截断距离收敛。
for rr in [0.01, 0.005, 0.0025]:
    print(json.dumps(impedance(0.39, 0.15, 0.15, 1.6, res=rr)))
print(json.dumps(impedance(0.39, 0.15, 0.15, 1.6,
                           res=0.0025, extent=8)))
```

单线闭式交叉检查使用k=W/(W+2G)、k3=tanh(πW/4H)/tanh(π(W+2G)/4H)，令r1=K(k)/K(k′)、r3=K(k3)/K(k3′)，C0=2ε0(r1+r3)、C=2ε0(r1+Dk·r3)。有限体积边界改为单根中心线的Neumann对称边界，电压1V、半线宽0.4mm、零铜厚；此单线校准不能替代上面的差分求解。

