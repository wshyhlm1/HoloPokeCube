"""A5 print artwork. Run node tools/guide/art.cjs and node tools/guide/paths.cjs before this file."""
from pathlib import Path
from math import pi,sin,cos,atan,degrees
from reportlab.pdfgen import canvas
from reportlab.lib.units import mm
from reportlab.lib.colors import HexColor as col
from reportlab.pdfbase import pdfmetrics as fm
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.utils import ImageReader
W,H=148*mm,210*mm
import sys
mobile='--mobile' in sys.argv
if mobile:H=960
D=Path('tmp/pdfs/guide')
F=Path('output/pdf/宝可梦奇遇记-A5玩法指南.pdf')
if mobile:F=D/'mobile.pdf'
for k,f in [('R','msyh.ttc'),('B','msyhbd.ttc'),('T','STHUPO.TTF'),('A','ariblk.ttf'),('E','arialbd.ttf')]:
 fm.registerFont(TTFont(k,'C:/Windows/Fonts/'+f))
c=canvas.Canvas(str(F),pagesize=(W,H))
c.setTitle('HoloPokeCube · 宝可梦奇遇记')
c.setAuthor('HoloPokeCube')
c.setViewerPreference('PrintScaling','None')
navy='#1B3556';ink='#162E4C';gold='#FFCF49';white='#FFFFFF';red='#F45347';teal='#007482';cream='#FFFAEB'
def st(f,s=None,z=.8):
 if s:c.setStrokeColor(col(s))
 if f:c.setFillColor(col(f))
 c.setLineJoin(1);c.setLineCap(1);c.setLineWidth(z)
def txt(x,y,v,n,k='B',f=ink,mid=False,s=None,z=.8,ang=0):
 c.saveState();c.translate(x,H-y);c.rotate(ang);st(f,s,z)
 t=c.beginText(-fm.stringWidth(v,k,n)/2 if mid else 0,0);t.setFont(k,n)
 if s:t.setTextRenderMode(2)
 t.textOut(v);c.drawText(t);c.restoreState()
def box(x,y,w,h,r,f,s=None,z=.8,clip=False):
 st(f,s,z);p=c.beginPath();p.roundRect(x,H-y-h,w,h,r)
 if clip:c.saveState();c.clipPath(p,stroke=0,fill=0)
 else:c.drawPath(p,stroke=int(bool(s)),fill=int(bool(f)))
def path(L,f=None,s=None,z=.8,close=True):
 st(f,s,z);p=c.beginPath();p.moveTo(L[0][0],H-L[0][1])
 for t in L[1:]:
  if len(t)==2:p.lineTo(t[0],H-t[1])
  else:p.curveTo(t[0],H-t[1],t[2],H-t[3],t[4],H-t[5])
 if close:p.close()
 c.drawPath(p,stroke=int(bool(s)),fill=int(bool(f)))
def line(L,s=navy,z=1):path(L,None,s,z,False)
def dot(x,y,r,f,s=None,z=.8,h=None):
 h=r if h is None else h;st(f,s,z);c.ellipse(x-r,H-y-h,x+r,H-y+h,stroke=int(bool(s)),fill=int(bool(f)))
def star(x,y,r,f=gold,s=None):
 path([(x,y-r),(x+r*.25,y-r*.25),(x+.8*r,y),(x+r*.25,y+r*.25),(x,y+r),(x-r*.25,y+r*.25),(x-r*.8,y),(x-r*.25,y-r*.25)],f,s,.5)
import json
clips=json.loads((D/'paths.json').read_text('utf-8'))
def art(name,x,y,w):
 if name in clips:
  item=clips[name];k=(w*.96)/item['w']
  X=x+w*.02-item['x']*k;Y=y+w*.02-item['y']*k
  c.saveState();p=c.beginPath()
  for a,b,n in item['lines']:p.rect(X+a*k,H-Y-(b+1)*k,n*k,k)
  c.clipPath(p,stroke=0,fill=0)
  c.drawImage(item['file'],X,H-Y-item['H']*k,item['W']*k,item['H']*k)
  c.restoreState();return
 fi=str(D/(name+'.png'));a,b=ImageReader(fi).getSize();h=w*b/a
 c.drawImage(fi,x,H-y-h,w,h,mask='auto')
water=str(next(Path('水系素材').glob('*Generated_I ge_*.png')))
def wet(rect,x,y,w):
 a,b,d,e=rect;k=w/(d-a)
 box(x,y,w,(e-b)*k,0,None,clip=True)
 c.drawImage(water,x-a*k,H-y-(1024-b)*k,1024*k,1024*k,mask='auto')
 c.restoreState()
def ball(x,y,r):
 dot(x,y,r,white)
 path([(x-r,y),(x-r,y-1.33*r,x+r,y-1.33*r,x+r,y)],red)
 dot(x,y,r,None,navy,1.1);line([(x-r,y),(x+r,y)],navy,1.6)
 dot(x,y,r*.38,white,navy,1);dot(x,y,r*.19,'#D4ECFA')
def rotor(x,y,r):
 def pt(a,b):return (x+a*r,y+b*r)
 for i in range(4):
  def P(u,v):
   for j in range(i):u,v=-v,u
   return pt(u,v)
  path([P(0,0),P(-.54,-.46),P(-.36,-1.0),P(.3,-.51)],red if i%2==0 else white,navy,.75)
  path([P(0,0),P(-.36,-1),P(.3,-.51)],'#DB3834' if i%2==0 else '#B6DFF3',navy,.5)
 dot(x,y,r*.155,gold,navy,.7)
def device(x,y):
 c.saveState();c.translate(x,-y)
 dot(43,85,40,'#B6DACD',h=6)
 path([(3,40),(79,40),(79,72),(79,77,76,78,73,79),(46,88),(40,90,37,89,33,88),(6,80),(3,79,3,77,3,74)],white,navy,1.25)
 path([(41,51),(78,42),(78,74),(78,77,76,77,72,78),(41,88)],'#DAE6F2')
 path([(3,39),(79,39),(79,63),(42,75),(37,75),(3,64)],navy)
 path([(3,43),(3,40,6,37,10,36),(33,29),(40,26,43,27,48,29),(73,37),(78,39,79,40,79,44),(79,58),(42,70),(37,70),(3,59)],red,navy,1.25)
 path([(41,53),(78,42),(78,57),(41,69)],'#D63339')
 path([(5,40),(37,29),(43,28),(76,40),(41,52),(36,52)],'#FF9383')
 line([(7,44),(33,53)],'#FFB5A5',1.25)
 dot(25,68,8.6,navy);dot(25,68,6.4,white);dot(25,68,4.3,'#E0EAF2',navy,.55)
 path([(19,8),(40,1),(63,8),(63,39),(41,46),(19,39)],'#DAF7F9','#3C7F95',.85)
 path([(19,8),(41,15),(63,8),(41,1)],'#F4FFFF','#589CAA',.6)
 path([(19,39),(41,32),(63,39),(41,46)],'#91D2DF','#5399BA',.55)
 line([(41,15),(41,33)],'#83BFD0',.7)
 art('ditto_f1',27,11.5,27.5)
 line([(22,14),(22,25)],white,1.6);line([(57,32),(60,28)],white,1.2)
 c.restoreState()
# Illustrated title and meadow
box(15,15,W-30,149,15,None,clip=True)
c.linearGradient(0,H-15,0,H-164,[col('#BFEFFF'),col('#EDFCFA'),col('#FFF4C9')],extend=True)
for x,y in [(27,40),(348,65),(111,82),(266,94)]:
 for a,b,r in [(0,0,8),(10,-5,11),(23,-2,9),(32,1,7)]:dot(x+a,y+b,r,white)
 box(x-7,y,46,8,4,white)
path([(10,119),(56,96,113,132,149,112),(223,77,230,130,280,106),(330,78,372,102,416,91),(416,170),(10,170)],'#AEDC9C')
path([(9,126),(84,97,165,135,196,125),(274,99,354,124,414,106),(414,170),(8,170)],'#D8F09D')
path([(109,160),(140,148,107,130,173,117),(191,116),(137,142,206,134,261,167)],'#72CFEE')
for x,y,w in [(62,137,35),(160,137,36),(245,136,36)]:dot(x,y,w,'#96C67F' if x!=160 else '#47B9DC',h=5)
for x,y in [(25,133),(105,124),(275,132),(291,122),(121,117)]:
 for u in (-1,1):line([(x,y),(x+u*2,y-4)],'#58A557',1.45)
 dot(x,y-4,1.8,white);dot(x,y-4,.9,'#F7921F')
c.restoreState()
label='HoloPokeCube · Wonder Cube'
size=13.6;span=fm.stringWidth(label,'A',size);pos=-span/2
for ch in label:
 wi=fm.stringWidth(ch,'A',size);xx=pos+wi/2;pos+=wi
 yy=34.7+.00062*xx**2
 txt(W/2+xx,yy,ch,size,'A',navy,True,navy,2.4,-degrees(atan(.00124*xx)))
pos=-span/2
for ch in label:
 wi=fm.stringWidth(ch,'A',size);xx=pos+wi/2;pos+=wi
 txt(W/2+xx,34.7+.00062*xx**2,ch,size,'A',gold if abs(xx)<42 else '#FF9582',True,ang=-degrees(atan(.00124*xx)))
for y,f,s,z in [(72,navy,navy,3.2),(69,navy,navy,3.2),(69,gold,None,0)]:txt(W/2,y,'宝可梦奇遇记',31.6,'T',f,True,s,z)
ball(42,34,10)
box(337,24,59,19,9.5,white,navy,.8)
txt(366.5,37,'互动玩法',10.5,'B',navy,True)
art('pikachu_1',25,52,67)
line([(56.7,102),(86.5,68)],navy,2.8);line([(56.7,102),(86.5,68)],'#E3A252',1.6)
rotor(86.5,68,18.5)
art('squirtle_0',130,78,57);art('eevee_0',214,77,52)
device(307,52)
for x,y,r in [(28,59,4),(112,89,6),(200,96,5),(286,86,7),(391,61,5),(75,42,3.4),(320,62,4.5)]:star(x,y,r,gold,'#CC7F25')
box(20,143,379,21,8,'#FFE49A','#E1AA46',.85)
path([(36,145.5),(29,154),(34,154),(32,161),(41,151),(36,151)],gold,'#9F6320',.75)
txt(209.5,157.5,'插上电，看到皮卡丘拿着风车，放稳约 2 秒就可以玩啦！',11.4,mid=True)

def icon(i,x,y):
 c.saveState();c.translate(x,-y)
 skin='#FFDB9D'
 if i==0 or i==1:
  path([(-2,6),(-6,1),(-7,0,-6,-2,-4,-1),(-2,0),(-2,-5),(-2,-7,0,-7,0,-5),(0,-2),(1,-3,2,-3,2,-1.6),(3,-2.5,4,-2,4,-1),(6,-2,7,0,6,2),(5,6)],skin,navy,.85)
  box(-2.3,5.2,7.8,2.8,1,white,navy,.85)
  if i==0:
   for a,b in [(-5,-7),(-6,-4),(-3,-9)]:line([(a*.79,b*.75),(a,b)],'#D56F24',1.25)
  else:
   for a in (-7,2):line([(a,-4),(a-1,-9,a+4,-10,a+4,-5)],red,1.2)
 elif i==2:
  path([(-5,-3),(0,-5.6),(5,-3),(5,3),(0,5.6),(-5,3)],white,navy,.95)
  path([(0,0),(5,-3),(5,3),(0,5.6)],'#5EDBD7',navy,.9)
  line([(-5,-3),(0,0)],navy,.95)
  for a in (-1,1):line([(a*7,-4),(a*9,-2,a*9,2,a*7,4)],teal,1.3)
 elif i==3:
  line([(-7,-2),(1,-2),(6,-2,4,-8,1,-6)],navy,1.35)
  line([(-4,1),(5,1),(9,1,9,-4,6,-3)],'#138CC0',1.35)
  line([(-7,4),(0,4),(4,4,3,9,0,7)],navy,1.35)
 elif i==4:
  for a in (-3,0):
   path([(a-4,5),(a-5,-3),(a-5,-4,a-3,-5,a-2,-1),(a,-5),(a+1,-8,a+3,-6,a+2,-4),(a+4,-6),(a+6,-7,a+7,-5,a+4,-2),(a+6,-3),(a+8,-3,a+7,-1,a+6,1),(a+2,6),(a-1,7)],skin,navy,.85)
  for a in (-7,-3,1):line([(a,-7),(a-1,-9)],'#8C62C9',1.05)
 c.restoreState()
def arrow(x,y,k):
 line([(x,y),(x+13,y),(x+10,y-2.7)],k,1.18);line([(x+13,y),(x+10,y+2.7)],k,1.18)
def panel(y,h,t,tank=False):
 box(16,y,387.5,h,11,'#E6F9FA' if tank else '#FFF8E8','#75C9D0' if tank else '#EDC674',1.2)
 box(16,y-10,115,23,11.5,'#82DFE4' if tank else '#FFD46A')
 txt(48,y+6.6,t,14.3)
 if tank:
  path([(26,y-3),(33,y+2),(39,y-5,44,y-4,45,y+1),(41,y+7,37,y+6,33,y+2),(26,y+6)],teal)
  dot(42,y+1,.85,white)
 else:
  dot(35,y+1,5.4,'#FFAC21','#C77415')
  for i in range(8):
   a=i*pi/4;line([(35+7*cos(a),y+1+7*sin(a)),(35+9*cos(a),y+1+9*sin(a))],'#B5651B',1.1)
def rows(top,items,k,tank=False):
 for i,(a,b) in enumerate(items):
  y=top+i*20.7
  icon(i,37,y-4)
  txt(55,y,a,11.55)
  arrow(112,y-4,k)
  txt(142,y,b,11.1,'R')
  if i<len(items)-1:
   c.saveState();c.setDash(1.4,2.5);line([(54,y+6.8),(277,y+6.8)],'#9CD4DB' if tank else '#E6CCA0',.65);c.restoreState()
if mobile:
 import fitz
 for y,iswater in [(193,False),(463,True)]:
  panel(y,243,'鱼缸模式' if iswater else '日常模式',iswater)
  if iswater:
   wet((700,544,989,950),290,y-14,48)
   art('totodile',340,y-8,53)
   txt(32,y+40,'倒过来停半秒，再放正。再翻一次返回。',14,'B',teal)
   items=['给三只小精灵喂食','换一位水系小精灵','换个背景，加速游泳','吹出泡泡，让小锯鳄进化']
  else:
   art('gengar_1',334,y-25,58)
   items=['逗它玩，改变剧情','使出专属招式','看看它有什么反应','对准麦克风，小精灵进化','换下一只小精灵']
  for i,v in enumerate(items):
   yy=y+(83 if iswater else 44)+i*43
   icon(i,37,yy-6)
   txt(56,yy,['敲一下','敲两下','摇一摇','吹气','拍两下手'][i],16)
   arrow(132,yy-6,teal if iswater else '#BB651D')
   txt(160,yy,v,16,'R')
   if i<len(items)-1:line([(34,yy+16),(386,yy+16)],'#ACDCDD' if iswater else '#EDDBB1',.7)
 box(16,722,387,143,14,navy)
 wet((36,584,334,956),19,739,81)
 txt(108,751,'藏在日常里的三个彩蛋',19,'B',gold)
 for i,v in enumerate(['呆呆兽被咬住尾巴，敲一下救它。','发现豆豆眼？敲两下识破百变怪！','胖丁唱歌时轻敲外壳，请它再唱。']):
  txt(108,783+i*31,v,15,'R',white)
 txt(210,895,'持续摇晃 5 秒显示二维码。',15,'B',teal,True)
 txt(210,918,'停稳后轻摇，或短按 BOOT 返回。',14,'B',teal,True)
 txt(210,945,'摇晃或翻转前，请先固定好棱镜和电路板。',13,'R',ink,True)
 c.showPage();c.save()
 target=Path('output/mobile/guide.jpg');target.parent.mkdir(exist_ok=True)
 with fitz.open(F) as d:
  d[0].get_pixmap(matrix=fitz.Matrix(3,3)).save(str(target),jpg_quality=93)
  d[0].get_pixmap().save(str(D/'phone.png'))
 sys.exit()
panel(183,123,'日常模式')
rows(211,[('敲一下','逗它玩，改变剧情'),('敲两下','使出专属招式'),('摇一摇','看看它有什么反应'),('吹气','对准麦克风，小精灵进化'),('拍两下手','换下一只小精灵')],'#BB651D')
# Gengar with a curling puff of lavender mist
for x,y,r in [(309,271,10),(327,269,18),(356,269,15),(377,273,10)]:dot(x,y,r,'#E7DDFC')
dot(342,278,46,'#E7DDFC',h=7.2);dot(342,276,29,'#CEBBF5',h=4)
art('gengar_1',294,192,97)
star(291,211,5,'#9F81EE');star(375,199,5.6);star(385,255,4,'#9F81EE')
txt(342,297,'耿鬼',9,'B','#573E86',True)
panel(327,139,'鱼缸模式',True)
box(136,317,250,23,11.5,'#E6F9FA')
txt(261,332.5,'上下翻转，倒着停半秒再放正。再翻一次回到日常。',9.6,'B',teal,True)
rows(359,[('敲一下','给三只小精灵喂食'),('敲两下','换一位水系小精灵'),('摇一摇','切换背景，加速游泳'),('吹气','吹出泡泡，让小锯鳄进化')],teal,True)
box(17,345,385,120,10,None,clip=True)
for x,y,r in [(305,363,3),(288,373,5),(372,361,4),(380,371,2.3),(282,402,3),(308,419,5),(320,408,2)]:
 dot(x,y,r,'#FBFFFF','#67BEC8',.8)
path([(242,468),(289,440,312,467,360,432),(402,410,401,383,411,373),(411,470)],'#A6E4EA')
path([(280,473),(310,444,356,473,410,413),(410,473)],'#6CCEDD')
c.restoreState()
wet((700,544,989,950),277,337,65)
art('totodile',326,379,71)
for x,y,r in [(326,456,19),(364,457,12),(387,448,8)]:line([(x-r,y),(x+r,y)],'#E8FFFF',1.35)
path([(30,452),(36,441),(42,452)],gold,'#9C6718',.75)
txt(36,450.7,'!',8.4,'A',ink,True)
txt(48,451.6,'摇晃或翻转前，请先固定好棱镜和电路板。',9.1,'B','#2B5366')
box(16,476,387.5,102,11,navy)
wet((36,584,334,956),21,477,80)
star(28,493,5.4);star(94,498,4.4);star(382,494,6);star(370,507,3)
txt(111,498,'藏在日常里的三个彩蛋',14,'B','#FFDC72')
for i,(a,b) in enumerate([('救出呆呆兽','尾巴被咬住时，敲一下外壳。'),('识破百变怪','发现豆豆眼？敲两下！'),('让胖丁返场','唱歌时轻敲外壳，请它再唱一遍。')]):
 y=521+20.5*i
 dot(116,y-4,2.7,gold)
 txt(126,y,a,11,'B','#FFE79D')
 txt(200,y,b,10.8,'R',white)
c.showPage();c.save()
print(F,F.stat().st_size)


