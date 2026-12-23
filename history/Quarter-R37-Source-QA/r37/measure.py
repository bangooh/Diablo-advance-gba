from probe import *
import sys
sys.path.insert(0,str(root))
from tools.campaign.pose_codec import encode as pose
from build_monsters import decode,read_mpq,mpyq
mpq=mpyq.MPQArchive(str(Path.home()/'Downloads/DIABDAT.MPQ'),listfile=False)
from build_armor import crop
from PIL import Image
pal=read_mpq(mpq,r'Levels\L1Data\L1_1.PAL')
colors=[tuple(((v>>s)&31)*255//31 for s in (0,5,10)) for v in struct.unpack_from('<168H',rom,0x8f0d0)]
lut=[min(range(168),key=lambda j:sum((colors[j][k]-pal[i*3+k])**2 for k in range(3))) for i in range(256)]+[255]
def town():
 for folder,c in zip(['Warrior','Rogue','Sorceror'],['WLS','RLB','SLT']):
  for t in 'LMH':
   code=c[0]+t+c[2]
   for act in ['WL','ST']:
    raw=read_mpq(mpq,fr'PlrGFX\{folder}\{code}\{code}{act}.CL2')
    for d,group in enumerate(decode(raw,96)):
     for i,(h,rows) in enumerate(group):
      if act=='ST' and i%5:continue
      yield code,act,d,i,crop((96,h,48,h-6,bytes(lut[v] for r in rows for v in r)))
def zz(d):return zlib.compress(d,9)[2:-4]
if __name__=='__main__':
 from collections import Counter
 a=Counter()
 for c,b,d,i,(_,_,_,_,p) in town():
  if d==0:a[b]+=min(len(pose(p) or p),len(encode(p)))*8;a[b+'z']+=len(zz(p))*8
 print(a)
 s=0;seen=set()
 for i in range(4080):
  sh=struct.unpack_from('<H',rom,0x1244fc+i*12+4)[0];d=unpack(i)
  if d in seen:continue
  seen.add(d)
  if i<272:s+=min(len(pose(d) or d),len(encode(d)))
  else:s+=min(len(zz(d)),sh&32767)
 print('free',5518900-s)
