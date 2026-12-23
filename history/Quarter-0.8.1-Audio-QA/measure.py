from scipy.signal import correlate,resample_poly
import numpy as np
y=resample_poly(np.fromfile('../r7/Wound01.raw','i1').astype(float),2731,512)
for name in ['mute','normal','off','cancel']:
 x=np.fromfile(name+'.raw','<i2').astype(float)
 print(name,len(x),x.min(),x.max(),np.std(x[-300000:]))
 if name not in ('mute','normal'):continue
 k=correlate(x,y[:65536],'valid').argmax()
 print(k,k/32768,x[k-15000:k-500].std())
 for t in (0,10*32768,len(y)-32768):
  z=x[k+t-1000:k+t+33768];s=y[t:t+32768]
  a=correlate(z,s,'valid').argmax()
  print(t,round(np.corrcoef(z[a:a+32768],s)[0,1],3))
 if name=='mute':(x[k-4096:k+len(y)+6200]*26000/abs(x[k:k+len(y)]).max()).astype('<i2').tofile('demo.raw')
