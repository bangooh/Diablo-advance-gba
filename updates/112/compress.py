from collections import Counter
from pathlib import Path
import re,struct
d=bytearray(Path('R97.gba').read_bytes())
base=0x23a574
a=[]
for i in range(19):
 x=struct.unpack_from('<I',d,base+4*i)[0]-0x8000000
 a.append(bytes(d[x:x+2+d[x]*d[x+1]]))
# Huffman code for 63 symbols including transparent runs
import heapq
rows=[re.sub(b'\xff{1,31}',lambda m:bytes([170+len(m[0])]),r[2:]) for r in a]
h=[(n,[b]) for b,n in Counter(b''.join(rows)).items()]
heapq.heapify(h)
bits={x[1][0]:'' for x in h}
tree=[]
while len(h)>1:
 n,l=heapq.heappop(h);m,r=heapq.heappop(h)
 for b in l:bits[b]='0'+bits[b]
 for b in r:bits[b]='1'+bits[b]
 heapq.heappush(h,(n+m,l+r))
def emit(pre):
 for b,code in bits.items():
  if pre==code:return b
 i=len(tree);tree.extend([0,0])
 tree[i]=emit(pre+'0');tree[i+1]=emit(pre+'1')
 return i+256
print(len(bits),sum(len(bits[b]) for r in rows for b in r)//8)
assert emit('')==256
end=0x23b96e
z=bytearray(struct.pack('<%dH'%len(tree),*tree))
for i,r in enumerate(rows):
 ss=''.join(bits[b] for b in r)
 stream=int((ss+'0'*7)[:(len(ss)+7)//8*8],2).to_bytes((len(ss)+7)//8,'big')
 struct.pack_into('<I',d,base+4*i,0x823a636+len(z))
 z.extend(a[i][:2]+stream)
 out=bytearray();v=256
 for b in ss:
  v=tree[v-256+int(b)]
  if v<256:
   out.extend([255]*(v-170) if v>170 else [v]);v=256
 assert bytes(out)==a[i][2:]
print(hex(0x23a636+len(z)))
assert 0x23a636+len(z)<=0x23b040
d[0x23a636:0x23a636+len(z)]=z
