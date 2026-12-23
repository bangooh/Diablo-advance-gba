from pathlib import Path
import subprocess, numpy as np,re
clips=[]
for c,key in enumerate(['0','80','40']):
 start=f'160 12:8 40 14:1 40 14:1 60 16:{key} 40 14:1 45 14:1 100'
 for test in ['voice','entry']:
  if test=='voice':
   cmd=start+' w2025fac=0 242 w203fea0=5 49 w203fea0=5 91 w203fea0=200 184'
   rom='test.gba'
   want=[28+4*c,19+2*c,20+2*c,25+c]
  else:
   cmd=start+' w2025fac=0 100 w2029a98=4 100 w2029a98=8 100 w2029a98=c 100 w2025fac=1 60 w2025fac=0 100'
   rom=str(next(Path('.').glob('*Greetings-R4.gba')))
   want=[28+4*c+j for j in range(4)]+[31+4*c]*2
  log=subprocess.run(['./check',rom,*cmd.split()],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,check=True).stderr.decode()
  Path(f'{test}{c}.log').write_text(log)
  print(log.splitlines()[-len(want):],flush=True)
  assert [int(x) for x in re.findall('cue (\\d+)',log)][-len(want):]==want
  if test=='voice':
   x=np.fromfile('audio.raw','<i2')
   s=x[-round(566*32768*280896/16777216):].copy()
   print('range',s.min(),s.max(),flush=True)
   s[:2048]=(s[:2048]*np.linspace(0,1,2048)).astype('i2')
   s[-4096:]=(s[-4096:]*np.linspace(1,0,4096)).astype('i2')
   clips.extend([s,np.zeros(12000,dtype='i2')])
np.concatenate(clips).tofile('demo.raw')
