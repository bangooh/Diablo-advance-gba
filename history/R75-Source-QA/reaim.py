import math,subprocess
from pathlib import Path
def v(a):return int.from_bytes(Path('end').read_bytes()[a:a+4],'little',signed=True)
for deg in [45,90,-45,-90,135,-135,180]:
 args=Path('hit').read_text().split(' 40 @aim')[0].split()+['40','10:2','w2028a6c=0']
 x=0x1880+round(math.sin(math.radians(deg))*256)
 z=0xe80-round(math.cos(math.radians(deg))*256)
 for a,b in [(0x28a7c,x),(0x28a80,z),(0x28a8c,x),(0x28a90,z),(0x28a94,0x4fff),(0x28a96,0x4fff),(0x28a98,6),(0x28a9a,0xff),(0x28a9e,0),(0x28aa0,0),(0x28aa2,0)]:args.append('w%x=%x'%(a+0x2000000,b))
 subprocess.run(args+['30','@end'],stdout=-3,stderr=-3,check=True)
 print(deg,v(0x399f0),v(0x28a28),v(0x28a18),v(0x28a94)&65535)
 assert v(0x399f0)==(1 if abs(deg)<=90 else -1) and v(0x28a18)==0
 assert ((v(0x28a94)&65535)<20479)==(abs(deg)<=90)
print("PASS")
