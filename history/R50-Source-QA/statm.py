import numpy as np, struct,sys
for f in sys.argv[1:]:
 b=open(f,'rb').read()
 a=[]
 for i in range(17192):
  o,w,h=struct.unpack_from('<IHH',b,0xb89e4+i*16)
  n=struct.unpack_from('<H',b,0xfbc64+i*2)[0]
  p=0x71ba78+o
  x,y=struct.unpack_from('<HH',b,p+4) if n>=32768 and b[p]==32 else (w,h)
  a.append([w,h,x,y])
 a=np.array(a);w,h,x,y=a.T;s=x*y/(w*h)
 print(f,len(s),sum(s<1),np.median(s),sum(x*y)/sum(w*h),np.percentile(s,[0,10,25,75,95]),sum(s<.5),sum(s<.25))
 for o in (0xb89e4,0xcf804,0xcfd64):print(hex(o),a[(o-0xb89e4)//16])
