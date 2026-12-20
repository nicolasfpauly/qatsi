"""Build coverage spans from Nico's T3 Chords vector artwork. Cairo only needed to regenerate."""
import sys,subprocess
import ctypes as C, ctypes.util, json, re, math, pathlib
from pathlib import Path
src=json.loads(Path("art/source.json").read_text())
g,font,bank=(src[k] for k in ('g','font','bank'))
lib=C.CDLL(ctypes.util.find_library("cairo") or "/opt/homebrew/lib/libcairo.dylib")
P,I,D=C.c_void_p,C.c_int,C.c_double
def call(k,ret,*args):
 f=getattr(lib,"cairo_"+k);f.restype=ret;f.argtypes=args;return f
W=int(sys.argv[1]) if len(sys.argv)>1 else 400
H=W//2
buf=(C.c_ubyte*(W*H))()
surf=call("image_surface_create_for_data",P,P,I,I,I,I)(buf,2,W,H,W)
cr=call("create",P,P)(surf)
def fn(k,n=0):
 f=call(k,None,P,*([D]*n));return lambda *a:f(cr,*a)
move,line,curve,close,fill,stroke,width,arc,save,restore,translate,scale=[fn(k,n) for k,n in zip("move_to line_to curve_to close_path fill stroke set_line_width arc save restore translate scale".split(),[2,2,6,0,0,0,1,5,0,0,2,2])]
call('set_line_join',None,P,I)(cr,1)
def path(s):
 if type(s)==list:arc(*s,0,math.tau);return
 a=re.findall(r'[A-Za-z]|-?(?:\d+\.?\d*|\.\d+)',s);i=0
 while i<len(a):
  if a[i].isalpha():op=a[i];i+=1
  if op=='Z':close();continue
  if op=='C':curve(*map(float,a[i:i+6]));i+=6;continue
  if op!='V':x=float(a[i]);i+=1
  if op!='H':y=float(a[i]);i+=1
  (move if op=='M' else line)(x,y)
  if op=='M':op='L'
out=['/* T3 vector coverage, native panel masks, 4-bit antialias */']
data=[];sprites=[]
def start():
 call('surface_flush',None,P)(surf);C.memset(buf,0,W*H);call('surface_mark_dirty',None,P)(surf);save();scale(W/320,W/320)
def finish(name):
 restore();call('surface_flush',None,P)(surf)
 raw=bytes(buf);runs=[];x0=W;y0=H;x1=y1=0
 # Low-pass the analytic area coverage before quantisation. Transpose spans for the LCD.
 cols={}
 for y in range(H):
  for m in re.finditer(rb'[^\0]+',raw[y*W:y*W+W]):
   for x,c in enumerate(m.group(),m.start()):
    for xx,u in ((x-1,7),(x,86),(x+1,7)):
     if not 0<=xx<W:continue
     row=cols.setdefault(xx,[0]*(H+2))
     row[y]+=u*c*7;row[y+1]+=u*c*86;row[y+2]+=u*c*7
 for x,row in sorted(cols.items(),reverse=True):
  a=bytes(round(15*(v/2550000)**0.86) if v else 0 for v in row[1:-1])
  for m in re.finditer(rb'[^\0]+(?:\0{1,3}[^\0]+)*',a):
   y=m.start();v=m.group();x0=min(x0,x);y0=min(y0,y);x1=max(x1,x+1);y1=max(y1,y+len(v))
   runs.append((x,y,v))
 assert runs,name
 off=len(data)
 for x,y,v in runs:
  data.extend([x-x0,y-y0,len(v)])
  for j in range(0,len(v),2):data.append(v[j]|((v[j+1]<<4) if j+1<len(v) else 0))
 data.extend([0,0,0])
 out.append('#define '+name+' '+str(len(sprites)))
 sprites.append((off,x0,y0,x1-x0,y1-y0))
def word(name,t,x,y,h,m,wt='M',space=36):
 seq=[];offset=0;lo=bot=1e6;hi=top=-1e6
 for c in t:
  if wt+c not in font:offset+=280;continue
  adv,(l,b,r,u),d=font[wt+c];lo=min(lo,offset+l);hi=max(hi,offset+r);bot=min(bot,b);top=max(top,u);seq.append((offset,d));offset+=adv+space
 sy=h/700;sx=min(sy,m/(hi-lo))
 start();translate(x-sx*(lo+hi)/2,y+sy*(bot+top)/2);scale(sx,-sy)
 for idx,(off,d) in enumerate(seq):
  save();translate(off,0);path(d);fill()
  if name.startswith('ROM') and h==9.4 and t[idx]=='I':
   l,b,r,u=font[wt+'I'][1];mid=(l+r)/2
   path(f'M{mid-50} 830 L{mid+50} 830 L{mid+50} 930 L{mid-50} 930 Z');fill()
  restore()
 finish(name)
def shape(i,w=None):
 d,_,sw=g[i];path(d)
 if sw:width(w or sw);stroke()
 else:fill()
for i in range(5):
 start();shape(i,1.3);finish('FRAME'+str(i))
# E5, Figma 277:247. Inset from the nearest edge, repeated across octaves.
# Correct the isolated 2 px shift of 277:286 using 277:262 as the reference.
insets=[9.27,8.86,9.27,9.28,9.27]
j=0
for i in range(24):
 dot=g[6+2*i][0]
 if isinstance(dot,list):
  coords=list(map(float,re.findall(r'[0-9.]+',g[5+2*i][0])))
  x0,x1=min(coords[::2]),max(coords[::2])
  dot[0]=x1-insets[j%5] if j%5 in (0,3) else x0+insets[j%5]
  dot[1:]=[97.56,6.57];j+=1
 start();shape(5+2*i,1.5 if isinstance(dot,list) else 1.18);shape(6+2*i,1.24);finish('KEY'+str(i))
assert j==10
for i in range(53,69):
 start();shape(i);finish('DIAL'+str(i))
for c in 'ABCDEFG':word('ROOT'+c,c,30.5,53.5,49.5,30,'R')
for name,t,x,y,h,m in [('SHARP','#',55,39,21,17),('ADD','ADD',27,18,10,25),('FLAT5','5',57.5,18,10,6),('FLAT9','9',57.5,18,10,6),('ALT','#',48,18,10,8),('TWO','2',71,18,10,6),('FOUR','4',84,18,10,6),('ELEVEN','11',98,18,10,10),('THIRTEEN','13',112,18,10,12),('DIM','DIM',133,18,10,20),('LETTER_M','M',80,40,21.5,16.7),('FIVE','5',80,40,21.5,15),('SIX','6',80,40,21.5,15),('SEVEN','7',98.5,40,21.5,14),('NINE','9',114,40,21.5,14),('SUS','SUS',134,31.7,9.4,21),('AUG','AUG',134,46,9.4,21),('MAJ','MAJ',74,66,22,47),('MIN','MIN',124.5,66,22,38.5)]:
 word(name,t,x,y,38 if t=='#' and name=='SHARP' else h,m,'R',8 if len(t)>1 else 36)
start();path('M46.5 13V23C53 19 51 15 46.5 18');width(1.2);stroke();finish('FLAT')
start();path('M267 48C267 36 283 36 283 47C283 54 278 53 278 58C278 61 276 62 274 62 M271 47C271 42 279 42 279 47 M285 50H291M288 47L291 50L288 53 M301 40V59');width(1.35);stroke()
for j in range(4):arc(298.5,59-4.6*j,2.1,0,math.tau);fill()
finish('EAR')
def words(pref,ls,x,y,h,m):
 for i,t in enumerate(ls):word(pref+str(i),t,x,y,h,m)
words('MODE',['FREE','DEG','STEP','REC'],289,18,10,31)
words('VOICE',['CLOSE','INV 1','INV 2','INV 3','DROP 2','SPREAD','AUTO'],232,18,10,41)
word('VOICING','VOICING',185,18,9.5,46)
for i,t in enumerate(['LEAD','PASS','BORR']):word('RULE'+str(i),t,235,42+i*14.8,10.2,31,'R')
for i,t in enumerate(['AUTO','LEAD','ON','OFF']):word('MORE'+str(i),t,231,[42,56,71,71][i],9,39)
word('ZERO','0',159,76,8,6);word('PLUS4','+4',207,76,8,12)
words('BASS',['+1','+2','+3','+4'],184,76,7,14)
words('LISTEN',['REC','PLAY'],279,71,9.5,26)
words('SCALE',['MAJ','MIN','DOR','MIXO'],208,18,10,43)
words('TONIC','C C# D D# E F F# G G# A A# B'.split(),170,18,11,23)
words('QUAL',['TRIADE','SUS4','SUS2','7TH','ADD9'],240,18,9,25)
words('HINT',['DEG','STEP'],285,44,8,35)
words('SPEED','OFF 1/96 1/48 1/32 1/24 1/16 1/12 1/8 1/6 1/4 1/3 1/2'.split(),170,18,10,27)
words('DIR',['UP','DOWN','RANDOM','BOUNCE','SKIP','IN','OUT','PICK','TRAVIS','GLASS','ADD','SUB','PHASE','OSTIN','MIRROR'],196.5,69,9.7,33)
words('PROGMODE',['ONCE','LOOP','HOLD'],289,18,10,31)
words('PERIOD',['1 BEAT','2 BEAT','1 BAR','2 BAR','4 BAR'],178,18,9.2,41)
words('RUNMODE',['ONCE','LOOP','HOLD'],238,18,10,28)
words('ENV',['EVEN','FADE','ACCEL'],285.5,65.5,9.6,39)
# All three layers share the axis of the frame, x = (261 + 310) / 2.
for mode in range(3):
 start();width(1.15)
 for i in range(5):
  x=269.5+(i*(12-i) if mode==2 else 8*i)
  move(x,38+(i*3 if mode==1 else 0));line(x,55)
 stroke();finish('BARS'+str(mode))
for i in range(3):
 start();arc(285.5+(i-1)*8,75.5,1.65,0,math.tau);fill();finish('PIP'+str(i))
# Humanise: a small walking figure with two offset motion marks.
start();translate(246,56);scale(.9,.9);translate(-246,-56)
arc(249,49,1.95,0,math.tau);fill()
call('set_line_cap',None,P,I)(cr,1);width(1.55)
path('M242 56L245 53L248 52L247 58L244 62L241 63 M247 58L250 60L251 65 M248 52L250 55L253 56');stroke()
width(1.05);path('M240 51L243 51 M239 59L242 59');stroke()
finish('HUMAN')
words('DIGIT','0123456789',10,10,9,7)
words('FAMILY',['POP','ROCK','JAZZ','CLASSIC','BASS','FILM','WORLD'],178,18,9.3,41)
words('PRESET',[p['short'] for p in bank],229,18,11,45)
words('STEPDIGIT','0123456789',10,10,9,5)
word('OFFMSG','OFF',160,80,15,48)
word('DRUMMSG','SYNTH ONLY',160,80,13,110)
symbols=sorted(set(s for p in bank for s in p['steps'])|set('I II III IV V VI VII i ii iii iv v vi vii'.split()))
rows=[]
for j,s in enumerate(symbols):
 base,_,bass=s.partition('/')
 acc,rom,suf=re.fullmatch('([b#]?)([iIvV]+)(.*)',base).groups()
 degree=['I','II','III','IV','V','VI','VII'].index(rom.upper())
 root=[0,2,4,5,7,9,11][degree]+{'b':-1,'':0,'#':1}[acc]
 b=([0,2,4,5,7,9,11][int(bass[-1])-1]-int('b' in bass)) if bass else -1
 q=5 if 'dim' in suf else int(rom.islower());e=3 if suf=='maj7' else 2 if '7' in suf else 0
 rows.append((root,q,e,int(suf=='m7b5'),b))
 t=rom.upper()+('/'+bass.replace('b','-') if bass else {'dim':'O','dim7':'O7','maj7':'M7','m7b5':'-5'}.get(suf,suf))
 word('ROM'+str(j),('B' if acc=='b' else acc)+t,20,18,9.4 if rom.islower() else 12,20,'M',115)
def table(rows):return ',\n'.join('{'+','.join(map(str,row))+'}' for row in rows)
out+=['typedef struct {int off;short x,y,w,h;} Sprite;','static const Sprite sprite[]={'+table(sprites)+'};','static const unsigned char coverage[]={'+',\n'.join(','.join(map(str,data[i:i+80])) for i in range(0,len(data),80))+'};','static const signed char progression[][5]={'+table(rows)+'};']
fams=list(dict.fromkeys(p['group'] for p in bank))
out+=['static const unsigned char songs[][17]={'+table([[fams.index(p['group']),len(p['steps'])]+[symbols.index(s) for s in p['steps']] for p in bank])+'};','static const unsigned char romans[]={'+','.join(str(symbols.index(s)) for s in 'I II III IV V VI VII i ii iii iv v vi vii'.split())+'};']
if len(sys.argv)>1:
 print(json.dumps([sprites,data]));sys.exit()
allsp=[];alldata=[]
for w in (320,376,400):
 sp,dd=(sprites,data) if w==400 else json.loads(subprocess.check_output([sys.executable,__file__,str(w)]))
 assert len(sp)==len(sprites)
 allsp.extend([[o+len(alldata),x,y,a,b] for o,x,y,a,b in sp]);alldata.extend(dd)
out=[x for x in out if not x.startswith(('static const Sprite','static const unsigned char coverage'))]
out+=['#define NS '+str(len(sprites)),'static const Sprite atlas[]={'+table(allsp)+'};','static const unsigned char coverage[]={'+',\n'.join(','.join(map(str,alldata[i:i+80])) for i in range(0,len(alldata),80))+'};']
pal=[(104,150,255),(0,235,147),(249,249,255),(255,65,100),(68,63,88),(121,117,140),(197,194,221),(0,0,0),(0,166,105),(81,73,89)]
def rgb(r,g,b,f):return (round(r*31*f/255)<<11)|(round(g*63*f/255)<<5)|round(b*31*f/255)
out+=['static const uint16_t palette[][16]={'+table([[rgb(*c,i/15*dim) for i in range(16)] for dim in (1,.24) for c in pal]+[[rgb(*pal[2],(1-i/15)*dim) for i in range(16)] for dim in (1,.24)])+'};']
Path('art.h').write_text('\n'.join(out)+'\n')
Path("qatsi.svg").write_text('<svg xmlns="http://www.w3.org/2000/svg" width="320" height="160" viewBox="0 0 320 160"><path fill="none" stroke="#000000" stroke-width="1" d="M5 5L6 5"/></svg>')
print(len(sprites),len(data))
