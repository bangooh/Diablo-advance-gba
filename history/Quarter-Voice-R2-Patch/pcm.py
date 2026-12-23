from scipy.signal import resample_poly
import numpy as np,wave
def convert(path):
 with wave.open(path) as f:
  x=np.frombuffer(f.readframes(f.getnframes()),'<i2' if f.getsampwidth()==2 else 'u1').reshape(-1,f.getnchannels()).mean(axis=1)
  return resample_poly(x-(128 if f.getsampwidth()==1 else 0),6144,f.getframerate())
names=['dintro','dtowne','dlvla','dlvlb','dlvlc','dlvld']
if __name__=='__main__':
 for n in names:
  x=convert(n+'.wav')
  print(n, [int(z.std()) for z in np.array_split(x[:614400],10)])
 exec(open('music.py').read().split('for n')[0])
 for n in ['Titlemov','Titlslct']:
  open(n+'.wav','wb').write(read_mpq(a,'Sfx\\Items\\'+n+'.wav'))
  print(n,len(convert(n+'.wav')))
