"""Independent source-asset raster comparison for frontend and loading screens."""
from pathlib import Path
import sys,struct,re
import numpy as np
from PIL import Image
R=Path(__file__).resolve().parents[2];G=R.parent/'diablo-gba-reference/game-source/generated'
sys.path.insert(0,str(G.parent/'tools'));from lz77 import decompress
V=R/'build/native-front-captures'
def frames(name):
 data=(G/(name+'.lz')).read_bytes();n=struct.unpack_from('<I',data)[0]
 return [np.frombuffer(decompress(data[o:]),dtype=np.uint8).reshape(160,240).copy() for o in struct.unpack_from('<'+'I'*n,data,4)]
def palette(name,packed=True):
 raw=(G/(name+('.lz' if packed else '.bin'))).read_bytes()
 if packed:raw=decompress(raw)
 curve=[0,3,5,6,7,9,10,11,12,13,14,15,16,17,18,19,20,20,21,22,23,24,24,25,26,27,27,28,29,30,30,31]
 out=[]
 for c in struct.unpack('<256H',raw):
  v=[(c>>s)&31 for s in [0,5,10]];m=max(v)
  v=[min(31,((x*curve[m]+m//2)//m)*12//10) if m else 0 for x in v]
  out.append([(x<<3)|(x>>2) for x in v])
 return np.array(out,np.uint8)
pal=palette('front_palette')
font=np.frombuffer((G/'front_font.lz').read_bytes(),np.uint8).reshape(2,40,8,8)
widths=(G/'front_font_widths.lz').read_bytes();letters='ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 /:-'
def text(im,center,y,s,sel):
 x=center-sum(widths[letters.index(c)] for c in s if c in letters)//2
 for c in s:
  if c not in letters:continue
  g=font[sel,letters.index(c)]
  for yy in range(8):
   for xx in range(8):
    if g[yy,xx] and 0<=x+xx<240 and 0<=y+yy<160:im[y+yy,x+xx]=g[yy,xx]
  x+=widths[letters.index(c)]
focus=np.array(list(map(int,re.findall(r'\d+',re.search(r'front_focus81.*?=\{(.*?)\};',(G/'frontend_stage81.h').read_text(),re.S)[1]))),np.uint8).reshape(8,10,10)
actual=np.array(Image.open(V/'floor01.ppm'));best=38401
for im in frames('front_screens')[15:]:
 for j,label in enumerate(['SINGLE PLAYER','MULTI PLAYER','CREDITS','EXIT DIABLO']):text(im,120,76+j*16,label,int(j==0))
 for cursor in focus:
  canvas=im.copy()
  for x in [43,187]:
   patch=canvas[75:85,x:x+10];patch[cursor!=0]=cursor[cursor!=0]
  # Version string identifies this distinct shoulder-view build.
  delta=np.any(pal[canvas][:145]!=actual[:145],axis=2).sum();best=min(best,int(delta))
assert best==0,best
print('PASS native main menu: 34800 pixels match reference art/font/focus/palette')
for base,name in [(100,'tristram'),(200,'cuttt')]:
 raw=(G/('loading_'+name+'.bin')).read_bytes()
 want=palette('loading_'+name+'_palette',False)[np.frombuffer(raw,np.uint8).reshape(160,240)]
 mask=np.ones((160,240),bool);mask[140:147,20:220]=False
 candidates=[]
 for p in V.glob('floor*.ppm'):
  number=int(p.stem[5:])
  if base<=number<base+100:
   got=np.array(Image.open(p));candidates.append((int(np.any(got!=want,axis=2)[mask].sum()),p.name))
 best=min(candidates);assert best[0]==0,best
 print('PASS native loading',name,':',best[1],', 37000 background pixels match source')
# Stable ground anchors: <=1 native pixel of foot motion, no 7..16px padding.
h=(R/'campaign/town_assets.h').read_text()
def data(n,w):
 v=list(map(int,re.findall(r'\d+',re.search(r'\b'+n+r'\[[^;]+?=\{(.*?)\};',h,re.S)[1])))
 return [v[i:i+w] for i in range(0,len(v),w)]
f=data('townNpcFrames',6)
for x,z,start,count in data('townNpcs',4):
 gaps=[r[5]-r[3] for r in f[start:start+count]]
 assert min(gaps)==0 and max(gaps)<=1,gaps
print('PASS all nine NPC animation ground anchors')

credits=np.array(Image.open(V/'floor02.ppm'))
assert int(np.all(credits[26:153,:230]==255,axis=2).sum())>50
print('PASS credit-name white palette override')
bank=(R/'campaign/town-bank.bin').read_bytes()
for row,name in zip(data('nativeLoading',2),['cuttt','cutl1d','cut2','cut3','cut4','tristram']):
 off,n=row
 assert decompress(bank[off:off+n])==(G/('loading_'+name+'.bin')).read_bytes()
print('PASS all six loading artwork streams match port bytes')
