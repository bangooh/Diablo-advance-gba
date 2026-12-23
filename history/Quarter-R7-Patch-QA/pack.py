import wave,subprocess,numpy as np,struct
from scipy.signal import resample_poly
from pathlib import Path
import mpyq,os
from extract_assets import read_mpq
archive=mpyq.MPQArchive(os.environ['D']+'/DIABDAT.MPQ',listfile=False)
Path('Wound01.wav').write_bytes(read_mpq(archive,r'Sfx\Towners\Wound01.wav'))
bank=bytearray()
with open('tracks.h','w') as f:
 print('static const unsigned tracks[][2]={',file=f)
 print('{0,59},{2065,245},{10640,254},{19530,197},{26425,191},',file=f)
 for name in ['Wound01']:
  with wave.open(name+'.wav') as w:
   y=np.frombuffer(w.readframes(w.getnframes()),'<i2' if w.getsampwidth()==2 else 'u1').reshape(-1,w.getnchannels()).mean(axis=1)
   x=resample_poly(y-y.mean(),3072,w.getframerate())
  x=x-x.mean()
  x=90*np.tanh(x*(30/(90*x.std())))
  x[:64]*=np.linspace(0,1,64);x[-64:]*=np.linspace(1,0,64)
  x=np.pad(x,(0,(-len(x))%128))
  code=subprocess.check_output(['./encode'],input=np.round(x*64).astype('<i2').tobytes())
  Path('decoded.raw').rename(name+'.raw')
  print(name,len(x)/3072,len(bank),len(code)//36,flush=True)
  print('{%d,%d},'%(33110+len(bank),len(code)//36),file=f)
  for i in range(0,len(code),36):
   a,p,b,q=struct.unpack_from('<H16sH16s',code,i)
   bank.extend((a|(b<<12)).to_bytes(3,'little')+p+q)
 print('};',file=f)
print(len(bank));assert len(bank)<0x144000
Path('boss.bin').write_bytes(bank)
