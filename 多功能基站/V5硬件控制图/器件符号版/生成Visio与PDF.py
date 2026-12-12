from pathlib import Path
import json, time
import win32com.client, pythoncom
from win32com.client import VARIANT
from PIL import ImageFont
import fitz

ROOT=Path(__file__).parent.resolve()
pages=json.loads((ROOT/'矢量图元.json').read_text(encoding='utf-8'))
S=96.0
def rgb(c):
 c=c.lstrip('#')
 if c=='white':c='FFFFFF'
 return 'RGB('+','.join(str(int(c[i:i+2],16)) for i in [0,2,4])+')'
def coords(p,xy):return xy[0]/S,(p['h']-xy[1])/S
def style(sh,fill=None,stroke=None,sw=1):
 sh.CellsU('LineWeight').FormulaU=f'{sw*.75} pt'
 if stroke:sh.CellsU('LineColor').FormulaU=rgb(stroke)
 else:sh.CellsU('LinePattern').ResultIU=0
 if fill:
  sh.CellsU('FillPattern').ResultIU=1;sh.CellsU('FillForegnd').FormulaU=rgb(fill)
 else:sh.CellsU('FillPattern').ResultIU=0
app=win32com.client.DispatchEx('Visio.Application')
app.Visible=False;app.AlertResponse=7
doc=None
try:
 doc=app.Documents.Add('')
 for pi,p in enumerate(pages):
  pg=doc.Pages.Item(1) if pi==0 else doc.Pages.Add()
  pg.Name=p['name'];pg.PageSheet.CellsU('PageWidth').ResultIU=p['w']/S;pg.PageSheet.CellsU('PageHeight').ResultIU=p['h']/S
  for j,a in enumerate(p['items']):
   k=a['k']
   if k=='rect':
    sh=pg.DrawRectangle(a['x']/S,(p['h']-a['y']-a['h'])/S,(a['x']+a['w'])/S,(p['h']-a['y'])/S)
    style(sh,a['fill'],a['stroke'],a['sw'])
    if a['r']:sh.CellsU('Rounding').ResultIU=a['r']/S
   elif k=='circle':
    sh=pg.DrawOval((a['x']-a['r'])/S,(p['h']-a['y']-a['r'])/S,(a['x']+a['r'])/S,(p['h']-a['y']+a['r'])/S)
    style(sh,a['fill'],a['stroke'],a['sw'])
   elif k in ['poly','line']:
    pts=a['pts']+([a['pts'][0]] if k=='poly' else [])
    vals=[v for pt in pts for v in coords(p,pt)]
    sh=pg.DrawPolyline(tuple(vals),0)
    style(sh,a['fill'] if k=='poly' else None,a['stroke'] if k=='poly' else a['c'],a['sw'])
    if k=='line':
     if a['arrow']:sh.CellsU('EndArrow').ResultIU=4
     if a['both']:sh.CellsU('BeginArrow').ResultIU=4
     if a['dash']:sh.CellsU('LinePattern').ResultIU=2
   elif k=='text':
    f=ImageFont.truetype('C:/Windows/Fonts/msyhbd.ttc' if a['bold'] else 'C:/Windows/Fonts/msyh.ttc',a['fs'])
    ls=a['s'].split('\n');width=max(f.getlength(t) for t in ls)+12;height=a['fs']*1.55*len(ls)+5
    x=a['x']-({'left':0,'center':width/2,'right':width}[a['anchor']]);y=a['y']
    sh=pg.DrawRectangle(x/S,(p['h']-y-height)/S,(x+width)/S,(p['h']-y)/S)
    style(sh);sh.Text=a['s']
    sh.CellsU('Char.Font').FormulaU='FONT("Microsoft YaHei")'
    sh.CellsU('Char.Size').FormulaU=f'{a["fs"]*.75} pt';sh.CellsU('Char.Color').FormulaU=rgb(a['c'])
    sh.CellsU('Para.HorzAlign').ResultIU={'left':0,'center':1,'right':2}[a['anchor']]
    sh.CellsU('VerticalAlign').ResultIU=0
    for m in ['LeftMargin','RightMargin','TopMargin','BottomMargin']:sh.CellsU(m).ResultIU=0
    if a['bold']:sh.CellsU('Char.Style').ResultIU=1
   sh.NameU=f'{k}_{j:04d}'
  print('page',pi+1,p['name'],'shapes',pg.Shapes.Count,flush=True)
 doc.SaveAs(str(ROOT/'V5端机MCU控制图_器件符号版.vsdx'))
 doc.ExportAsFixedFormat(1,str(ROOT/'V5端机MCU控制图_器件符号版.pdf'),1,0)
finally:
 if doc:doc.Close()
 app.Quit()
d=fitz.open(ROOT/'V5端机MCU控制图_器件符号版.pdf')
for i,p in enumerate(d):p.get_pixmap(matrix=fitz.Matrix(1.333333,1.333333)).save(str(ROOT/f'{i+1:02d}_最终预览.png'))
print('exported',len(d),'pages',flush=True)
