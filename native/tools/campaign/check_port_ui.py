"""Compare emulator NPC pixels with the reference port's layout/font/palette.
Reads reference assets independently of the shoulder-view generated canvas.
"""
from pathlib import Path
import re,sys
import numpy as np
from PIL import Image
root=Path(__file__).resolve().parents[2]
ref=root.parent/'diablo-gba-reference/game-source'
views=Path(sys.argv[1])
raw=(ref/'source_assets/inventory/town.pal').read_bytes()
base=[tuple(raw[i*3+k]>>3 for k in range(3)) for i in range(256)]
slots=[171,205,252,253,254,207,175,223]
fixed=[(30,30,30),(19,20,24),(27,24,15),(31,23,23),(27,22,13),(12,12,12),(8,8,8),(4,4,4)]
pal=base.copy()
for i,c in zip(slots,fixed):pal[i]=c
font=(ref/'source_assets/exocet/exocet-8x8-1bpp.bin').read_bytes()
sys.path.insert(0,str(ref/'tools'))
import pack_npc_cursor_stage62
cur=pack_npc_cursor_stage62.build()[0]['npc_menu_cursor.h'].decode()
cur=re.sub(r'/\*.*?\*/','',cur,flags=re.S)
cur=list(map(int,re.search(r'npc_menu_cursor\[.*?=\s*\{\s*\{([^}]+)',cur,re.S)[1].strip().strip(',').split(',')))
def nearest(c,table):return min(range(len(table)),key=lambda i:sum((a-b)**2 for a,b in zip(c,table[i])))
def glyph(ch):
 rows=font[ord(ch)*8:ord(ch)*8+7];bits=0
 for v in rows:bits|=v
 if not bits:return rows,0,3
 left=next(x for x in range(7) if bits&(128>>x));right=max(x for x in range(7) if bits&(128>>x))
 return rows,left,right-left+1
def width(s):return sum(glyph(c)[2]+1 for c in s)-1
shadow=nearest((6,6,6),base)
def text(im,s,y,ink,selected=False):
 x=(240-width(s))//2;start=x
 light=fixed[nearest(tuple(min(31,c*10//8) for c in pal[ink]),fixed)]
 dark=fixed[nearest(tuple(c*5//8 for c in pal[ink]),fixed)]
 for ch in s:
  rows,left,w=glyph(ch)
  for front in (False,True):
   for yy in range(7):
    for xx in range(w):
     bit=128>>(left+xx)
     if rows[yy]&bit:
      above=rows[yy-1] if yy else 0;below=rows[yy+1] if yy<6 else 0
      color=base[shadow] if not front else light if not above&bit else dark if not below&bit else pal[ink]
      im[y+yy+int(not front),x+xx+int(not front)]=color
  x+=w+1
 if selected:
  for y0 in range(8):
   for x0 in range(8):
    c=cur[y0*8+x0]
    if c:
     im[y+y0,start-13+x0]=base[c];im[y+y0,x+4+x0]=base[c]
def frame():
 im=np.zeros((160,240,3),dtype=np.uint8)
 table=[tuple(c*255//31 for c in rgb) for rgb in base]
 gold=base[nearest((150,128,80),table)];light=base[nearest((202,181,127),table)];dark=base[nearest((54,48,36),table)]
 for ty in range(20):
  for tx in range(30):
   if tx not in (0,29) and ty not in (0,19):continue
   for y in range(8):
    for x in range(8):
     v=(0,0,0)
     if (ty==0 and y<3) or (tx==0 and x<3):v=light if y==1 or x==1 else gold
     if (ty==19 and y>=5) or (tx==29 and x>=5):v=dark if y==7 or x==7 else gold
     im[ty*8+y,tx*8+x]=v
 return im
names=['Griswold the Blacksmith','Ogden the Tavern owner','Wounded Townsman','Adria the Witch','Gillian the Barmaid','Wirt the Peg-legged boy','Pepin the Healer','Cain the Elder','Farnham the Drunk']
talk=['Griswold','Ogden','townsman','Adria','Gillian','Wirt','Pepin','Cain','Farnham']
options={0:['Buy basic items','Buy premium items','Sell items','Repair items'],3:['Buy items','Sell items','Recharge staves'],5:['View item / 50 gold'],6:['Buy items'],7:['Identify an item']}
for npc,name in enumerate(names):
 expected=frame();text(expected,name,10,252);text(expected,'Would you like to:',36,252)
 merchant=npc in options;text(expected,'Talk to '+talk[npc],52 if merchant else 76,205,True)
 for i,label in enumerate(options.get(npc,[])):text(expected,label,68+i*16,171)
 text(expected,'B: Say goodbye',140,171)
 rgb=((expected.astype(np.uint16)<<3)|(expected>>2)).astype(np.uint8)
 actual=np.asarray(Image.open(views/f'floor{npc:02}.ppm'))
 diff=np.any(actual!=rgb,axis=2);n=int(diff.sum())
 Image.fromarray(rgb).save(views/f'reference-npc{npc}.png')
 if n:Image.fromarray((diff*255).astype(np.uint8)).save(views/f'diff-npc{npc}.png')
 print(f'NPC {npc}: {n} differing pixels / 38400')
 assert n==0,(npc,n)
print('PASS all nine NPC landing screens match reference source raster, 345600 pixels')
# Inventory native left frame/help and original 8px-cell item description.
expected=np.zeros((160,240,3),dtype=np.uint8)
source=Image.open(ref/'source_assets/inventory/Inv-gba.png')
for y in range(128):
 for x in range(120):
  if x<3 or x>=117 or y<3 or y>=125:expected[y,x]=base[source.getpixel((8+x,y))]
def help_text(s,x,y,ink):
 light=fixed[nearest(tuple(min(31,c*10//8) for c in pal[ink]),fixed)]
 dark=fixed[nearest(tuple(c*5//8 for c in pal[ink]),fixed)]
 for ch in s:
  rows,left,w=glyph(ch)
  for front in (False,True):
   for yy in range(7):
    for xx in range(w):
     bit=128>>(left+xx)
     if rows[yy]&bit:
      above=rows[yy-1] if yy else 0;below=rows[yy+1] if yy<6 else 0
      expected[y+yy+int(not front),x+xx+int(not front)]=(0,0,0) if not front else light if not above&bit else dark if not below&bit else pal[ink]
  x+=w+1
help_text('Inventory',60-width('Inventory')//2,5,252)
for s,x,y in [('L: drop',5,48),('R: use',65,48),('B: cancel',5,72),('A: Pick up',65,72)]:help_text(s,x,y,171)
# The reference inventory overlays its original 10-slot OBJ belt at y126.
belt_text=(ref/'generated/belt_tiles.h').read_text();belt_data=bytes(map(int,re.search(r'belt_tiles\[352\].*?=\{([^}]+)',belt_text)[1].split(',')))
right_text=(ref/'generated/belt_right_tiles.h').read_text();right_data=bytes(map(int,re.search(r'belt_right_tiles\[352\].*?=\{([^}]+)',right_text)[1].split(',')))
beltpal=[(0,0,0),(4,4,5),(10,10,11),(20,19,15),(8,0,0),(18,0,0),(31,3,0),(0,0,4),(0,0,18),(3,8,31),(31,26,0),(31,30,20),(2,2,3),(31,31,31),(20,20,20),(0,0,0)]
for slot in range(10):
 data=right_data if slot==9 else belt_data;code=slot+1 if slot<2 else 0
 for y in range(8):
  for x in range(8):
   v=data[code*32+y*4+x//2]>>(x%2*4)&15
   if v:expected[126+y,80+slot*8+x]=beltpal[v]
actual=np.asarray(Image.open(views/'floor13.ppm'))
rgb=((expected.astype(np.uint16)<<3)|(expected>>2)).astype(np.uint8)
n=int(np.any(actual[:128,:120]!=rgb[:128,:120],axis=2).sum())
print(f'Inventory native left panel: {n} differing pixels / 15360');assert not n
small=(ref/'source_assets/exocet/exocet-5x5-1bpp.bin').read_bytes()
for row,line in enumerate(['SKULL CAP','ARMOR: 2','DUR: 20/20']):
 x=(4+(22-len(line))//2)*8;y=(17+row)*8
 for ch in line:
  for front in (False,True):
   for yy in range(5):
    for xx in range(5):
     if small[ord(ch)*5+yy]&(128>>xx):expected[y+yy+(1 if front else 2),x+xx+(1 if front else 2)]=pal[171] if front else (8,8,8)
  x+=8
rgb=((expected.astype(np.uint16)<<3)|(expected>>2)).astype(np.uint8)
n=int(np.any(actual[136:,32:208]!=rgb[136:,32:208],axis=2).sum())
print(f'Inventory item description: {n} differing pixels / 4224');assert not n
print('PASS reference inventory frame, controls and native item-info raster')
n=int(np.any(actual[126:134,80:160]!=rgb[126:134,80:160],axis=2).sum())
print(f'Native 10-slot belt: {n} differing pixels / 640');assert not n
