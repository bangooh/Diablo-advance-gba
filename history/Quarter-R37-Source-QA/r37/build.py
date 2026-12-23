from measure import *
import hashlib,os,subprocess
assert hashlib.sha256(rom).hexdigest()=='89d8a413ea8b467ff2e5514034e51e74f2eef81192ea11f1be9df67ce7a2a00f'
r=bytearray(rom)
base=0x1aaccb4
limit=0x1ff03a0
os.environ.update(ZIG_GLOBAL_CACHE_DIR='/tmp/quarter-zig-cache',ZIG_LOCAL_CACHE_DIR='/tmp/quarter-zig-local')
def zig(args):subprocess.check_call([sys.executable,'-m','ziglang']+args.split())
zig('cc -target arm-freestanding-eabi -mcpu=arm7tdmi -marm -O2 -fno-builtin -nostdlib -Wl,-T,r37/link.ld -DTABLE=0x09aad0b4 r37/town.c -o r37/town.elf')
zig('objcopy -O binary r37/town.elf r37/town.bin')
code=Path('r37/town.bin').read_bytes()
assert len(code)<=1024
r[base:base+len(code)]=code
for a in [0x512b8,0x512c0]:struct.pack_into('<I',r,a,0xeb000000|((base-a-8)//4))
def check(data,raw):
 buf=ctypes.create_string_buffer(len(data))
 assert not lib.campaignFastDecode(buf,len(data),raw,len(raw)) and buf.raw==data
def fast(d):
 p=min(encode(d),pose(d) or bytes(65536),key=len);check(d,p);return p
def pad(p):return p+bytes(-len(p)%4)
records=[];seen={};actors=[]
starts=struct.unpack_from('<42H',rom,0x13043c)
for i in range(4080):
 off,n,w,h,x,y=struct.unpack_from('<IHBBhh',rom,0x1244fc+12*i)
 if off not in seen:
  d=unpack(i)
  p=rom[base+off:base+off+(n&32767)] if n else fast(d)
  check(d,p)
  a=max(j for j,m in enumerate(starts) if m<=i)%6
  priority=([3,6,4,2,2,2][a] if i>=272 else 7)
  seen[off]=len(records)
  records.append([pad(p),zz(d),priority,d])
  if 0<=i<272:
   end=struct.unpack_from("<I",rom,0x1244fc+12*(i+1))[0];records[-1]=[rom[base+off:base+end],bytes(end-off),0,d]
 actors.append(seen[off])
frames=[]
for c,act,d,i,(w,h,x,y,data) in town():
 p=fast(data)
 foot=[k for k,v in enumerate(data[-w:]) if v!=255]
 frames.append((len(records),w,h,x,y,(min(foot)+max(foot))//2-x,h-1-y))
 records.append([pad(p),zz(data),5 if act=='WL' else 1,data])
assert len(frames)==864
cursor=base+1024+16*len(frames)
need=cursor+sum(len(v[0]) for v in records)-limit
print('need',need)
def cost(i):
 a,b,prio,_=records[i];return (len(a)-len(pad(b)))/[1,1,1,2,3,6,8,10][prio]
slow=set()
for i in sorted(range(len(records)),key=cost,reverse=True):
 if need<=0 or cost(i)<=0:break
 a,b,_,d=records[i];assert zlib.decompress(b,-15)==d
 need-=len(a)-len(pad(b));slow.add(i)
from collections import Counter
print('remaining',-need,'deflate by class',Counter(records[i][2] for i in slow))
assert need<=0
ptr=[]
for i,(a,b,_,d) in enumerate(records):
 src=pad(b) if i in slow else a
 ptr.append((cursor,len(b) if i in slow else ((len(a)|32768) if records[i][2] else 0)))
 r[cursor:cursor+len(src)]=src;cursor+=len(src)
for j,k in enumerate(actors):
 at,n=ptr[k];struct.pack_into('<IH',r,0x1244fc+j*12,at-base,n)
for j,(k,*args) in enumerate(frames):
 at,n=ptr[k];struct.pack_into('<IHBBhhbbH',r,base+1024+j*16,0x8000000+at,n,*args,0)
assert cursor<=limit and len(rom)==len(r)
Path('r37/r37.gba').write_bytes(r)
print(hashlib.sha256(r).hexdigest())
