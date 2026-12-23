from info import *
import ctypes as c,zlib,pickle
from PIL import Image
from pathlib import Path
f=c.CDLL('r42/decoder.so').campaignFastDecode
dead=set()
for k in range(253):
 first,count=struct.unpack_from('<HB',b,746628+38*k+16)
 dead.update(info(i)[0] for i in range(first+count-1,first+count*8,count or 1))
groups={}
for i in range(N):
 a,w,h,n=info(i)
 if a in dead or not n or (n>=32768 and b[a]==32):continue
 groups.setdefault(a,[]).append(i)
 assert info(groups[a][0])==info(i)
def encode(im,w,h):
 sw,sh=im.size
 im=im.resize((w,h),Image.Resampling.NEAREST)
 out=bytearray(struct.pack('<II',32,w|(h<<16))+bytes(4*h))
 v=im.tobytes()
 for y in range(h):
  line=v[y*w:y*w+w];l=w-len(line.lstrip(b'\xff'));r=len(line.rstrip(b'\xff'))
  if l>=r:l=r=0
  out[8+2*y:10+2*y]=bytes((l,r));struct.pack_into('<H',out,8+2*h+2*y,len(out))
  out+=line[l:r]
 return bytes(out)+bytes(len(out)%2)
records=[]
for a,ids in groups.items():
 _,w,h,n=info(ids[0]);m=n&32767;src=b[a:a+m]
 if n&32768:
  sz=((w*h+1)&~1)+2*h
  d=c.create_string_buffer(sz);assert not f(d,sz,src,m)
  raw=d.raw[:w*h]
 else:
  raw=zlib.decompress(src,-15);assert len(raw)==w*h
 im=Image.frombytes('L',(w,h),raw)
 for scale in range(100,36,-4):
  enc=encode(im,round(w*scale/100),round(h*scale/100))
  if len(enc)<=m:
   records.append((a,ids,enc,scale));break
print(len(groups),len(records),collections.Counter(r[-1] for r in records))
pickle.dump(records,open('r42/romrows','wb'))
