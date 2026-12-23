import subprocess,struct,re
import numpy as np
from pathlib import Path
from scipy.signal import correlate,resample_poly
rom=next(Path('.').glob('*Greetings-R4.gba'))
b=rom.read_bytes()
cmd=Path('start').read_text().split()
names=['Griswold','Ogden','Wounded','Adria','Gillian','Wirt','Pepin','Cain','Farnham']
xy=[(54,24),(47,25),(16,55),(72,67),(35,21),(3,34),(47,8),(54,16),(63,3)]
frames=0
def ticks():return sum(int(i.split(':')[0]) for i in cmd if i[0]!='w')
events=[]
for i,(x,y) in enumerate(xy):
 if i==2:cmd+=['w202660a=1']
 cmd+=[f'w2025f98={x*256+128:x}',f'w2025f94={y*256+128:x}',f'w2032342={x:x}',f'w2032346={y:x}','25']
 st=ticks();cmd+=['15:1','220']
 events.append((len(cmd)+1,st))
 cmd+=['12:2','30','10:2','30']
log=subprocess.run(['./check',str(rom),*cmd],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,check=True).stderr.decode()
Path('contacts.log').write_text(log)
lines={int(s.split()[0]):s for s in log.splitlines()}
x=np.fromfile('audio.raw','<i2').astype(float)
demo=[]
for i,(ev,st) in enumerate(events):
 l=lines[ev];print(names[i],l)
 if i==2:continue
 index=40+i-(i>2)
 p,n=struct.unpack_from('<II',b,0x1ff1000+8*index)
 a=resample_poly(np.frombuffer(b,'i1',count=n,offset=p+0x18ebf98).astype(float),2731,512)
 j=int(st*280896/512)-3000;z=x[j:j+int(240*280896/512)]
 k=correlate(z,a,'valid').argmax()
 print('correlation',round(np.corrcoef(a,z[k:k+len(a)])[0,1],3))
 v=x[j+k-2400:j+k+len(a)+4400].copy()
 v[:2048]*=np.linspace(0,1,2048);v[-4096:]*=np.linspace(1,0,4096)
 demo.extend([v,np.zeros(7800)])
v=np.concatenate(demo);(v*28000/abs(v).max()).astype('<i2').tofile('preview.raw')
