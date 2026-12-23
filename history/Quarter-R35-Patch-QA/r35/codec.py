from assets import rom,struct
def decode(start):
 src=rom[start:start+4096];out=bytearray();p=4
 while len(out)<2560:
  flags=src[p];p+=1
  for bit in (128,64,32,16,8,4,2,1):
   if len(out)>=2560:break
   if flags&bit:
    a,c=src[p:p+2];p+=2;dist=((a&15)<<8|c)+1
    for _ in range((a>>4)+3):out.append(out[-dist])
   else:out.append(src[p]);p+=1
 return out
def pack(v):
 v=bytes(v);i=0;b=bytearray([16,0,10,0])
 while i<len(v):
  a=len(b);b.append(0)
  for j in range(8):
   if i==len(v):break
   for k in range(min(18,len(v)-i),2,-1):
    p=v.rfind(v[i:i+k],0,i+k-1)
    if p>=0:
     b[a]|=128>>j;b.extend(struct.pack('>H',((k-3)<<12)|(i-p-1)));i+=k;break
   else:b.append(v[i]);i+=1
 return b
