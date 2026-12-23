"""Assert only recessed cathedral portal pixels changed between built ROMs."""
from pathlib import Path
import struct,sys

def read(rom,symbols):
 b=Path(rom).read_bytes();sy={s[2]:int(s[0],16)-0x8000000 for l in Path(symbols).read_text().splitlines() if len(s:=l.split())==3}
 def decode(start):
  src=b[start:];size=int.from_bytes(src[1:4],'little');out=bytearray();p=4
  while len(out)<size:
   flags=src[p];p+=1
   for bit in (128,64,32,16,8,4,2,1):
    if len(out)>=size:break
    if flags&bit:
     a,c=src[p:p+2];p+=2;dist=((a&15)<<8|c)+1
     for _ in range((a>>4)+3):out.append(out[-dist])
    else:out.append(src[p]);p+=1
  return out
 mats=[]
 for i in range(17):
  off=struct.unpack_from('<I',b,sy['lowerMaterials']+i*16)[0];mats.append(decode(sy['townBank']+off))
 return mats,b[sy['townPalette']:sy['townPalette']+336]
a,pa=read(sys.argv[1],sys.argv[2]);b,pb=read(sys.argv[3],sys.argv[4]);assert pa==pb
for i in range(17):
 if i!=8:assert a[i]==b[i],i
changed=0
for i,(old,new) in enumerate(zip(a[8],b[8])):
 if old!=new:
  y=(i//32)*64//80;x=i%32;assert 26<=y<58 and 2<=x<=29 and new in (151,152);changed+=1
assert changed>500,changed
print('PASS',changed,'recessed portal pixels darkened; all16 other materials and entire town palette unchanged')
