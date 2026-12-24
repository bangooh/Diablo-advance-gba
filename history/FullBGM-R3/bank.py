import wave,subprocess,numpy as np,struct
from scipy.signal import resample_poly
from pathlib import Path
bank=bytearray()
with open('tracks.h','w') as f:
 print('static const unsigned tracks[][2]={',file=f)
 for name in ['dintro','dtowne','dlvla','dlvlb','dlvlc','dlvld']:
  with wave.open('../'+name+'.wav') as w:
   y=np.frombuffer(w.readframes(w.getnframes()),'<i2').reshape(-1,w.getnchannels()).mean(axis=1)
   x=resample_poly(y,3072,w.getframerate())
  x=x-x.mean()
  x=90*np.tanh(x*(16/(90*x.std())))
  x[:256]*=np.linspace(0,1,256);x[-256:]*=np.linspace(1,0,256)
  x=np.pad(x,(0,(-len(x))%128))
  code=subprocess.check_output(['./encode'],input=np.round(x*64).astype('<i2').tobytes())
  Path('decoded.raw').rename(name+'.raw')
  print(name,len(x)/3072,len(bank),len(code)//36,flush=True)
  print('{%d,%d},'%(len(bank),len(code)//36),file=f)
  for i in range(0,len(code),36):
   a,p,b,q=struct.unpack_from('<H16sH16s',code,i)
   bank.extend((a|(b<<12)).to_bytes(3,'little')+p+q)
 print('};',file=f)
print(len(bank));assert len(bank)<0x144000
Path('music.bin').write_bytes(bank)
