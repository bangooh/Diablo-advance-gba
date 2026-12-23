from mac import *
import statistics as st
out=open(sys.argv[1][:4]+'.log','w')
for k in [64,16,32,128,0]:
 reset(Path('raw').read_bytes());key(k)
 last=None;updates=[];images=[];direct=0;positions=[]
 for i in range(480):
  frame()
  v=read(0x2025fb4);xy=(read(0x2025f98),read(0x2025f94));im=pic.raw[:107520]
  if last:
   if v!=last[0]:updates.append(i);direct+=int(read(0x2024f58)&255==0)
   if im!=last[1]:images.append(i)
   if xy!=last[2]:positions.append(i)
  last=(v,im,xy)
 dur=[y-x for x,y in zip(updates,updates[1:])]
 print(k,round(len(updates)*59.7275/480,2),round(len(images)*59.7275/480,2),max(dur),direct,xy,len(positions),file=out,flush=True)
