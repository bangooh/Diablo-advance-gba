import os,sys,subprocess,struct,tempfile,csv
from pathlib import Path
os.environ.update(ZIG_GLOBAL_CACHE_DIR='/tmp/quarter-zig-cache',ZIG_LOCAL_CACHE_DIR='/tmp/quarter-zig-local')
subprocess.check_call([sys.executable,'-m','ziglang','cc','-target','arm-freestanding-eabi','-mcpu=arm7tdmi','-c','r47/trigger.s','-o','r47/trigger.o'])
subprocess.check_call([sys.executable,'-m','ziglang','objcopy','-O','binary','r47/trigger.o','r47/trigger.bin'])
tmp=tempfile.TemporaryDirectory()
b=bytearray(Path(sys.argv[1]).read_bytes())
patch=Path('r47/trigger.bin').read_bytes()
at=0x6fc280
assert at+len(patch)<0x6fc370
b[at:at+len(patch)]=patch
struct.pack_into('<I',b,0x403b4,0xea000000|((at-0x403bc)//4))
sys.argv[1]=tmp.name+'/QA.gba'
Path(sys.argv[1]).write_bytes(b)
exec(open('r46/roster.py').read().split('with open')[0])
clips=list(csv.DictReader(open('r47/events.csv')))
failed=[]
with open('r47/forced.csv','w') as f:
 w=csv.writer(f);w.writerow(['type','hp','remaining','id','expected1','expected2','peak'])
 for t in range(6,249):
  for hp in [20000,1]:
   LoadState(state);read()
   wr(a+8,t);wr(a+12,128);wr(a+24,hp*65537)
   peak=0;idx=0
   for i in range(40):
    press(1);data=read()
    if rd(0x3ff28)>=512:idx=rd(0x3ff28)
    peak=max(peak,max(map(abs,memoryview(data).cast('h')),default=0))
    if peak>100 and idx:break
   allowed=[int(v['id']) for v in clips[t*4+(2 if hp==1 else 0):][:2]]
   health=BusRead16(0x2028a6c)
   row=[t,hp,health,idx,*allowed,peak];w.writerow(row)
   if idx not in allowed or (health==0)!=(hp==1) or not peak:failed.append(row)
print('fail',len(failed),failed[:12])
