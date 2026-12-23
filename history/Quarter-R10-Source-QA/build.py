from assets import *
from hashlib import sha256
rom=bytearray(Path('base.gba').read_bytes())
assert sha256(rom).hexdigest()=='d3582a87dbe26d05858d15d07cfe93b5fc9bebdb020f4ffcc92c08144066add1'
pal=np.frombuffer(fetch('levels\\l1data\\l1.pal'),np.uint8).reshape(256,3).astype('i')
v=np.fromfile('palette.bin','<u2');gba=np.array([[(int(k)>>s&31)*255//31 for s in (0,5,10)] for k in v[:168]],dtype='i')
lut=((pal[:,None]-gba)**2).sum(axis=2).argmin(axis=1).astype('u1')
lut[0]=255
def words(p,*v):struct.pack_into('<%dI'%len(v),rom,p,*v)
def br(p,t,link=False):return (0xeb000000 if link else 0xea000000)|(((t-p-8)//4)&0xffffff)
# Keep baked crate frames, previous well conversions, item audio and all live prop tables.
spans=[(0x1f96b0,20986),(0x1f96b0+43001,0xe87),(0x1f7648,3902),(0x204d30,3902),(0x1f6148,3072),(0x1f7148,1024),(0x1d58dd,4152),(0x5c0a4,1344)]
defs=[('bkslbrnt',i)for i in range(6)]+[('pedistl',i)for i in range(4)]+[('armstand',0),('armstand',1),('weapstnd',0),('weapstnd',1),('bcase',2),('bcase',0),('book2',0),('book2',2)]
maps={21:0,22:2,23:6,24:4,25:10,26:12,27:14,32:16,33:10,34:12}
start=0x1ff0d40;table=start+112
assert rom[start:0x1ff1000]==b'\xff'*(0x1ff1000-start)
rows=[]
for name,j in defs:
 px,x,y=list(frames(name))[j]
 h,w=px.shape
 rows.append((lut[px].tobytes(),w,h,int(x),int(y)))
left=[s for a,s in spans]
def pack(order):
 if not order:return {}
 i=order[0];size=len(rows[i][0])
 for k in sorted(range(len(left)),key=lambda k:left[k]):
  if left[k]<size:continue
  left[k]-=size
  p=spans[k][0]+left[k]
  more=pack(order[1:])
  if more is not None:return {i:p,**more}
  left[k]+=size
 return None
print('size',sum(len(i[0])for i in rows),sum(left))
assert sum(len(i[0])for i in rows)<=sum(left)
loc=pack(sorted(range(len(rows)),key=lambda i:-len(rows[i][0])))
assert loc
for i,(buf,w,h,x,y) in enumerate(rows):
 p=loc[i];rom[p:p+len(buf)]=buf
 struct.pack_into('<IHHhh',rom,table+12*i,0x8000000+p,w,h,x,y)
 print(defs[i],hex(p),w,h,x,y)
# r0 WorldProp*, r1 spent. Preserve caller-saved obligations with a tail branch.
code=[0xe5d02004,0xe3520017,0x1a000004,0xe59f302c,0xe5d31000,0xe2511001,0x33a01000,0xe3510003,0x83a01003,0xe59f301c,0xe7d32002,0xe0821001,0xe0811081,0xe59f2010,0xe0821101,0xe5912000,0xe3a03000,br(start+68,0x5fa24),0x0202661d,0x08000000+table+12*len(rows),0x08000000+table]
# Encode PC-relative literal loads and bypass the pedestal clamp for other kinds.
code[2]=br(start+8,start+36)&0x0fffffff|0x10000000
for j,r,k in [(3,3,18),(9,3,19),(13,2,20)]:
 code[j]=0xe59f0000|(r<<12)|((k-j-2)*4)
words(start,*code)
for k,i in maps.items():rom[table+12*len(rows)+k]=i
words(0x53d84,br(0x53d84,start,True))
# Lever uses the existing original CEL frames shared by the dungeon switches.
words(0x53820,0xe1a00009,0xe1a02831,0xe2022001,0xe3a01001,br(0x53830,0x5ff50,True),br(0x53834,0x53884))
Path('Diablo-Quarter-v0.8.1-P3-R10.gba').write_bytes(rom)
print(sha256(rom).hexdigest())
