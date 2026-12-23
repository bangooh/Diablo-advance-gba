from check import *
codes={}
for j,v in enumerate(struct.unpack('<1024H',tab)):
 codes.setdefault(v>>4,(j,v&15))
def huffman(s,p):
 px=p.tobytes()
 colors=collections.Counter(px)
 colors.pop(255,None)
 ordered=sorted(colors,key=colors.get,reverse=True)
 ls=list(s[:5])+[len(ordered)]+ordered
 tokens={v:codes[i]for i,v in enumerate(ordered)}
 buf=bits=i=0
 while i<len(px):
  v=px[i];i+=1
  if v==255:
   j=i
   while i<len(px)and px[i]==255:i+=1
   run=i-j+1;k=run.bit_length()-1
   x,n=codes[64+k];x|=(run-(1<<k))<<n;n+=k
  else:x,n=tokens[v]
  buf|=x<<bits;bits+=n
  while bits>=8:ls.append(buf&255);buf>>=8;bits-=8
 if bits:ls.append(buf)
 if (len(ls)-6-len(ordered))%2:ls.append(0)
 ls.extend([0,0])
 return bytes(ls)
