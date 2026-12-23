from PIL import Image
import zlib
table=0x23dad6
bank=0x23e37e
raw=[]
for i in range(256):
 o,n,w,h,x,y=struct.unpack_from('<HHBBbb',b,table+8*i)
 d=zlib.decompress(b[bank+o:bank+o+n],-15)
 assert len(d)==w*h
 raw.append((Image.frombytes('L',(w,h),d),x,y))
end=struct.unpack_from('<H',b,table+256*8)[0]
data=bytearray()
for i,(im,x,y) in enumerate(raw):
 w,h=im.size
 W,H=round(w*.69),round(h*.69)
 struct.pack_into('<HHBBbb',b,table+8*i,len(data),0,W,H,round(x*W/w),round(y*H/h))
 data+=im.resize((W,H),Image.Resampling.NEAREST).tobytes()
assert len(data)<=end
b[bank:bank+len(data)]=data
start=0x248d58
assert bank+len(data)<=start and start+1536<=bank+end
for i in range(8):
 p=0x1597d7c+struct.unpack_from('<I',b,0x1154a0+i*4)[0]
 cells={}
 for j in range(62):
  lo,hi=b[0x1419e0+(62*i+j)*2:0x1419e2+(62*i+j)*2]
  pos=p+struct.unpack_from('<H',b,p+j*2)[0]
  for x in range(lo,hi):
   c=b[pos+x-lo]
   if c==255:continue
   k=x//4,j//4
   if k not in cells or c<cells[k][0]:cells[k]=c,x,j
 points=sorted(cells.values())[:96]
 for j,(col,x,y) in enumerate(points):
  struct.pack_into('<H',b,start+i*192+j*2,x+(y<<7)+((0 if col<13 else 1 if col<25 else 2)<<13))
 for j in range(len(points),96):struct.pack_into('<H',b,start+i*192+j*2,65535)
