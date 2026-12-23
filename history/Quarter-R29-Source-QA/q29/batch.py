from lab import *
import csv,math
def xy(z):return struct.unpack_from('<ii',z,0x25f94)[::-1]
def test(t):
 seed,i,k=t
 p=root.parent/f'seed{seed}'
 n='r29_%d_%d_%s'%t
 b=run(n,p/f's{i}','clear 30 clear '+k+' 50 @before 16:1 90 ready 180')
 a=Path('tests/'+n+'/before').read_bytes()
 x,y=xy(a)
 j=(p/f's{i}').read_bytes()
 u,v=struct.unpack_from('<ii',j,0x20134 if k=='down'else 0x20124)
 if k=='down':u=u*256+128;v=v*256+128
 else:u-=256;v-=384
 dist=round(math.hypot(x-u,y-v),1)
 dest=0 if b[0x25fac]else b[0x29a98]+1
 return [seed,i,k,x,y,dist,dest,b[0x25f70],dest==i+(1 if k=='down'else -1) and dist>=(300 if k=='down'else 280)]
with open('q29/batch.csv','w')as f:
 w=csv.writer(f);w.writerow('seed floor side x y distance destination mode pass'.split())
 for r in pool(test,[(s,i,k) for s in (0,7,17)for i in range(1,17)for k in ('down','up')if k!='down'or i<16]):w.writerow(r);f.flush()
