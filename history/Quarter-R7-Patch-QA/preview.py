from scipy.signal import correlate,resample_poly
import numpy as np
x=np.fromfile('full.raw','<i2').astype(float)
y=resample_poly(np.fromfile('Wound01.raw','i1').astype(float),2731,512)
k=correlate(x,y[:65536],'valid').argmax()
for t in (0,10*32768,len(y)-32768):
 z=x[k+t-1000:k+t+33768];s=y[t:t+32768]
 a=correlate(z,s,'valid').argmax()
 print(t,round(np.corrcoef(z[a:a+32768],s)[0,1],3))
v=x[k-4096:k+len(y)+6200].copy()
v[:4096]*=np.linspace(0,1,4096);v[-4096:]*=np.linspace(1,0,4096)
(v*28000/abs(v).max()).astype('<i2').tofile('demo.raw')
