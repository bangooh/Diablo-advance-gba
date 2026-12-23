from fresh import *
import math,json,random
seed=int(sys.argv[2])
out=Path('r47/control')/str(seed);out.mkdir(exist_ok=True)
def enemy(i):return 0x28a54+40*i
def tiles():
 a=iq(44)
 return {(i%80,i//80) for i in range(6400) if BusRead8(a+i) in ([1,3] if n==0 else [1])}
def sites():
 t=tiles()
 props=[(BusRead16(0x20375ca+i*8)//256,BusRead16(0x20375cc+i*8)//256) for i in range(rd(0x375c0))]
 t-=set(props)
 starts=[(x,z) for x,z in sorted(t) if all((x+i,z+j) in t for i in [-1,0,1] for j in [-1,0,1])]
 if not starts: starts=list(sorted(t))
 if not n:starts.sort(key=lambda v:(v[0]-52)**2+(v[1]-27)**2)
 else: random.Random(seed+n).shuffle(starts)
 return starts,t
def reset(x,z,yaw):
 LoadState(state);place(x*256+128,z*256+128);wr(0x28a4c,yaw);wr(0x28a50,yaw)
def framesDone():return rd(0x25fb4)
def run(mode,keys,frames):
 data=[];prev=framesDone();x,z=pos();path=0
 for f in range(frames):
  wr(0x28a48,70)
  press(1,keys(f))
  cur=framesDone();xx,zz=pos()
  path+=math.hypot(xx-x,zz-z);x,z=xx,zz
  data.append((cur-prev,x,z,rd(0x3aa24),rd(0x28a24),rd(0x25f70),rd(0x28a48)))
  prev=cur
  if f==90:shot(str(out/('%02d-%s.png'%(n,mode))))
 assert rd(0x25fac)==int(n==0) and rd(0x29a98)==max(0,n-1)
 assert all(r[0] in [0,1,2] and r[5]==0 for r in data),[r for r in data if r[0] not in [0,1,2] or r[5]][:3]
 return data,path/256
def record(m,data,path):
 print(n,m,round(sum(r[0] for r in data)*59.7275/len(data),2),round(path,1),round(sum(r[3] for r in data)/len(data),1),sum(r[4]>0 for r in data))
 (out/('%02d-%s.json'%(n,m))).write_text(json.dumps(dict(start=start,data=data,types=types)))
for n in range(17):
 state=ct.create_string_buffer(Path('r47/control/s%d-%d.bin'%(seed,n)).read_bytes());LoadState(state)
 types=[];start=pos();record('idle',*run('idle',lambda f:0,360))
 LoadState(state);starts,t=sites()
 ref=json.load(open(f'bench41/{seed}/{n:02}-walk.json'))
 x,z=ref['start'];dx=ref['data'][80][1]-x;dz=ref['data'][80][2]-z
 yaw=(64 if dx>0 else 192) if abs(dx)>abs(dz) else (0 if dz>0 else 128)
 for m in (['walk','clear'] if n else ['walk']):
  reset(x//256,z//256,yaw)
  if m=='clear':
   for i in range(80):wr(enemy(i)+24,0)
  press(25);start=pos()
  record(m,*run(m,lambda f:64 if f<180 else 128,360))
 if not n:continue
 x,z=starts[0];reset(x,z,0);start=pos()
 ids=[i for i in range(80) if 0<BusRead16(0x2000000+enemy(i)+24)<32768]
 assert len(ids)>=5
 random.Random(seed+n).shuffle(ids)
 if n==14 and seed==789013:ids.sort(key=lambda i:BusRead8(0x2000000+enemy(i)+28)==103)
 for i in ids[5:]:wr(enemy(i)+24,0)
 for i,(dx,dz) in zip(ids,[(0,170),(-180,100),(180,100),(-180,-110),(180,-110)]):
  a=enemy(i);types.append(BusRead8(0x2000000+a+28))
  for k in (0,8,16):wr(a+k,start[0]+dx);wr(a+k+4,start[1]+dz)
  wr(a+24,20000*65537);wr(a+28,types[-1]);wr(a+32,128);wr(a+36,0)
 press(12);record('fight',*run('fight',lambda f:1 if f%18<12 else 0,360))
