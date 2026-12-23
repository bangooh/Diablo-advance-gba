import struct
def share(b):
 base=0x29f180;limit=0x45fe80
 bank=b[base:limit]
 index=struct.unpack_from('<31424I',bank)
 cols=[bytes(bank[i:i+2560:32]) for i in index]
 unique=list(dict.fromkeys(cols))
 chains=list(unique);at=list(range(len(unique)));ends=list(range(len(unique)))
 for n in range(79,0,-1):
  table={}
  for i,c in enumerate(chains):
   if c:table.setdefault(c[:n],[]).append(i)
  for i,c in enumerate(chains):
   if not c:continue
   matches=table.get(c[-n:])
   if not matches:continue
   if matches[-1]==i:
    if len(matches)==1:continue
    matches[0],matches[-1]=matches[-1],matches[0]
   j=matches.pop()
   chains[i]=c+chains[j][n:];chains[j]=b''
   at[ends[i]]=j;ends[i]=ends[j]
 lanes=[bytearray() for _ in range(32)];locations={}
 for i in sorted(range(len(chains)),key=lambda i:-len(chains[i])):
  if not chains[i]:break
  k=min(range(32),key=lambda k:len(lanes[k]))
  pos=0;u=i
  while True:
   pos=chains[i].index(unique[u],pos)
   locations[unique[u]]=125696+k+(pos+len(lanes[k]))*32
   if u==at[u]:break
   u=at[u]
  lanes[k]+=chains[i]
 out=bytearray(125696+32*max(map(len,lanes)))
 for k,l in enumerate(lanes):out[125696+k:125696+k+32*len(l):32]=l
 for i,c in enumerate(cols):
  off=locations[c];assert out[off:off+2560:32]==c
  struct.pack_into('<I',out,4*i,off)
 print('shared',len(cols),len(unique),len(out),len(bank)-len(out))
 b[base:base+len(out)]=out
 return base+len(out),limit
if __name__=='__main__':
 import glob
 share(bytearray(open(glob.glob('r46/*.gba')[0],'rb').read()))
