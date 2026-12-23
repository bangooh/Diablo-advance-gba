"""Verify timeline, non-death imagery and corpse endpoints against pre-trim bank."""
from pathlib import Path
import re,zlib,ctypes,hashlib
R=Path(__file__).resolve().parents[2]
f=ctypes.CDLL(str(R/'build/tinf-test.so')).campaignFastDecode
f.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint]
def load(folder):
 h=(folder/'monster_assets.h').read_text();b=(folder/'monster-pixels.bin').read_bytes()
 frames=[tuple(map(int,re.findall(r'-?\d+',s))) for s in re.findall(r'\{([^{}]+)\}',h.split('monsterFrames[]={')[1].split('};')[0])]
 arr=lambda name:list(map(int,re.search(name+r'\[\]=\{([^}]+)',h)[1].split(',')))
 imgs=[]
 for frame,n,escape in zip(frames,arr('campaignFrameBytes'),arr('campaignFrameEscape')):
  data=b[frame[0]:frame[0]+(n&32767)]
  if n&32768:
   out=ctypes.create_string_buffer(frame[1]*frame[2]);assert f(out,len(out),data,len(data))==0;raw=out.raw
  else:raw=zlib.decompress(data,-15)
  imgs.append((frame[1:],escape,hashlib.sha256(raw).digest()))
 types=h.split('monsterTypes[]={')[1].split('};')[0]
 return imgs,types
old,types=load(R/'build/campaign-palette');new,newtypes=load(R/'campaign');assert types==newtypes and len(old)==len(new)
checked=0;deaths=0
for kind,t in enumerate(types.splitlines()):
 for action,(a,n,r) in enumerate(re.findall(r'\{(\d+),(\d+),(\d+)\}',t)):
  a,n=int(a),int(n)
  for d in range(8):
   start=a+d*n
   if action in (0,1,4) and kind>=6 and n>=(8 if action==0 else 16):
    assert old[start]==new[start] and old[start+n-1]==new[start+n-1]
    assert set(new[start:start+n])<=set(old[start:start+n])
    assert len(set(new[start:start+n]))<=(n+1)//2
    deaths+=1
   else:
    assert old[start:start+n]==new[start:start+n];checked+=n
print('PASS unchanged animation count/rate tables and timeline; unmodified/legacy frame checks:',checked)
print('PASS reduced stand/death/walk directional clips:',deaths,'; retained original poses, first/final geometry and colors')
