from pathlib import Path
import subprocess,struct,numpy as np
from scipy.signal import correlate,resample_poly
b=Path('test.gba').read_bytes()
args=Path('start').read_text().split()+['w3007114=0','90']
for i in range(1,19):args.extend([f'w203fea0={i:x}','120'])
subprocess.run(['./check','test.gba',*args],stdout=subprocess.DEVNULL,stderr=open('all.log','w'),check=True)
x=np.fromfile('audio.raw','<i2').astype(float)
for i in range(1,19):
 p,n=struct.unpack_from('<II',b,0x1ff1000+i*8)
 y=resample_poly(np.frombuffer(b,'i1',n,0x18ebf98+p).astype(float),2731,512)
 j=len(x)-round((19-i)*120*280896/512)
 z=x[j-1000:j+65000]
 k=correlate(z,y,'valid').argmax()
 print(i,round(np.corrcoef(z[k:k+len(y)],y)[0,1],3),int(np.max(abs(z))))
