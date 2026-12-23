from mac import *
out=open(sys.argv[1][:4]+'.long','w')
for k in [16,32,64,128]:
 reset(Path('raw').read_bytes());key(0)
 for i in range(260):frame()
 key(k);n=0;last=read(0x2025fb4);a=[]
 for i in range(480):
  frame();v=read(0x2025fb4)
  if v!=last:a.append(i)
  last=v
 print(k,round(len(a)*59.7275/480,2),max(y-x for x,y in zip(a,a[1:])),file=out,flush=True)
