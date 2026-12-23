from flow import *
from shops import xy
from concurrent.futures import ThreadPoolExecutor
from struct import pack_into
def patch():
 raw=bytearray(rom.read_bytes())
 hook=0x20a44
 target=hook+8+(int.from_bytes(raw[hook:hook+4],'little')&0xffffff)*4
 p=0x1ffb800
 code=[0xe92d401f,0xe59f4024,0xe5940000,0xe3500000,0x0a000004,0xe3a01000,0xe5841000,0xe3a01c7f,0xe59fc00c,0xe1a0e00f,0xe12fff1c,0xe8bd401f,0xea000000|(((target-p-56)//4)&0xffffff),0x203fea0,0x8040e10]
 code[1]=0xe59f4028
 code[4]=0x0a000005
 code[8]=0xe59fc010
 assert not any(raw[p:p+60])
 pack_into('<15I',raw,p,*code)
 pack_into('<I',raw,hook,0xeb000000|((p-hook-8)//4))
 Path('override.gba').write_bytes(raw)
def load(i):return '-../map/'+('s'+str(i) if i else 't')+' '
def pos(x,y):return f' w2025f98={x*256+128:x} w2025f94={y*256+128:x} w2032342={x:x} w2032346={y:x} 22'
def q(i,s,t=0):return ' b%x=%x b%x=%x'%(0x2026604+i,s,0x2026614+i,t)
def item(n,j=1):return f' w{0x2029794+j*16:x}={n:x}'
def npc(i):return pos(*xy[i])+a+a
def kill(slot,k):return ' clear w%x=1 b%x=%x w203fea0=%x 60'%(0x2028a54+slot*40+24,0x2028a54+slot*40+28,k,slot)
def summary(name,m):
 print(name,info(m)[0],msg(struct.unpack_from('<I',m,0x3aa20)[0]),[x for x in m[0x29794:0x29a80:16] if x!=255],[(m[j+6],m[j+7]) for j in range(0x39fb0,0x3a0b0,8) if m[j+6]],flush=True)
def prep():
 for i in (0,1,2,3,6,7):yield 'town%d'%i,load(0)+q(7,1)+q(15,1)+npc(i)
 for i,stage,slot,k,f in [(6,1,79,55,2),(2,7,78,97,4),(3,3,78,98,8),(5,0,48,96,16),(11,1,78,104,13),(12,1,79,50,3),(13,1,79,10,2),(15,6,36,100,15)]:
  yield 'kill%d'%i,load(f)+q(i,2,stage)+(' w2029a98=%x'%{12:18,13:16,15:19}[i] if i in (12,13,15) else '')+kill(slot,k)
 for f in (4,5,7,8,9,13,15):
  m=Path('map/f%d'%f).read_bytes()
  for j,x,y,k,t in info(m)[2]:
   if k in range(17,25) or k==27:yield 'obj%d'%k,load(f)+' clear'+q(7,1)+q(15,1)+pos(x,y)+a
 for i,f,k in [(2,4,97),(3,8,98),(4,14,103)]:
  x,y=next((x,y)for j,t,x,y in info(Path('map/f%d'%f).read_bytes())[1] if t==k)
  yield 'mob%d'%i,load(f)+pos(x,y)+(a+' 20')*4
def batch(gen):
 def go(t):
  name,args=t
  summary(name,run(name,args,'203fea0' in args))
 with ThreadPoolExecutor(5) as pool:list(pool.map(go,gen))
if __name__=='__main__':patch();batch(prep())
