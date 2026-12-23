from run import names
import numpy as np
from scipy.signal import correlate,resample_poly
clips=[]
for i,n in enumerate(names):
 x=np.fromfile(n+'/audio.raw','<i2').astype(float)
 y=resample_poly(np.fromfile(n+'.raw','i1').astype(float),2731,512)
 k=correlate(x,y[:32768*2],'valid').argmax()
 print(n,k/32768,end=' ')
 for t in [0,len(y)//2,len(y)-32768]:
  s=y[t:t+32768];j=k+t
  z=x[j-2048:j+32768+2048]
  a=correlate(z,s,'valid').argmax()
  print(round(np.corrcoef(z[a:a+len(s)],s)[0,1],3),end=' ')
 print()
 v=x[k-2500:k+len(y)+4800].copy()
 v[:2048]*=np.linspace(0,1,2048);v[-4096:]*=np.linspace(1,0,4096)
 clips.extend([v,np.zeros(8500)])
z=np.concatenate(clips);print('max',abs(z).max());(z*28000/abs(z).max()).astype('<i2').tofile('demo.raw')
