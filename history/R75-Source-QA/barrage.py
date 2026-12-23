import struct,subprocess,sys,math
from pathlib import Path
def read(name,off=0x28a00):
 b=Path(name).read_bytes()
 def w(o):return struct.unpack_from('<i',b,o)[0]
 return [w(off),w(0x28a50),w(0x28a30),w(0x296ec),b[0x28a24],w(0x28a10),w(0x28a54+24)&65535,w(0x25f98),w(0x25f94)]
def test(rom,hero,deg,dist=256,facing=128):
 x,z=0x1880,0xe80
 args=['./sim',rom+'.gba','-'+hero,'clear','b20375c0=0','w2028a4c=80','w2028a50=%x'%facing,'w2025f98=1880','w2025f94=e80','w2032342=18','w2032340=8000','w2032346=e','w2032344=8000','w2028a00=ffff','w2028a02=ffff','20']
 dx=round(math.sin(math.radians(deg))*dist);dz=-round(math.cos(math.radians(deg))*dist)
 for a,b in [(0x28a54,x+dx),(0x28a58,z+dz),(0x28a64,x+dx),(0x28a68,z+dz),(0x28a6c,0x4fff),(0x28a6e,0x4fff),(0x28a70,6),(0x28a72,0xff),(0x28a76,0),(0x28a78,0),(0x28a7a,0)]:args.append('w%x=%x'%(a+0x2000000,b))
 args+=['@pre','10:2','@press','25','@follow','35','@finish']
 subprocess.run(args,check=True,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
 print(rom,hero,deg,read('press'),read('follow')[:7],read('finish')[:7])
 if rom=='QR75':
  delta=(deg+facing*360/256-180+180)%360-180
  expected=abs(delta)<112.5
  sel=read('press')[3 if hero=='rogue' else 2]
  assert (sel==0)==expected,(hero,deg,facing,sel)
  assert (struct.unpack_from('<i',Path('press').read_bytes(),0x399f0)[0]==0)==expected
  assert (read('finish')[6]<20479)==expected
if __name__=='__main__':
 for h in ['rogue']:
  for face in [128,160]:
   for d in range(0,360,45):test(sys.argv[1],h,d,facing=face)
 print('PASS')
