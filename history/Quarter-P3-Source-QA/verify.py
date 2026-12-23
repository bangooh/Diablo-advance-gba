from qa import *
import numpy as np,struct
def read(name):
 return [list(map(int,l.split()[1:])) for l in Path(name+'/log').read_text().splitlines()if l.startswith('S ')]
def pcm(name):return np.fromfile(name+'/audio.raw','<i2').astype(float)
def cues():
 cmd=start+' w3007114=0 100'
 for i in range(74):
  block=i//3*10+(i%3)*3 if i<66 else 220+(i-66)*5
  n=(3,3,4)[i%3] if i<66 else 5
  slot=0x203ff28+12*(i>=66)
  cmd+=f' w{slot:x}={i:x} w{slot+4:x}={block:x} w{slot+8:x}={n:x} 30'
 run(('clips',cmd))
 x=pcm('clips')
 rms=[]
 for i in range(74):
  a=len(x)-round((74-i)*30*280896/512)
  rms.append(round(x[a+3400:a+5400].std(),1))
 print('clips RMS',min(rms),max(rms))
 assert min(rms)>10
 for name in ['normal','mute','off','arena','door','end','altar','chest','spell0','stack','clips']+['mob%d'%i for i in (1,8,9,10,12,16)]:
  s=read(name);assert max(row[7]for row in s)==0,name
 assert read('normal')[-1][8]&32 and read('mute')[-1][8]&32
 assert max(row[6]for row in read('off'))==0 and pcm('off')[-300000:].std()<1
 assert {s[0] for s in read('arena') if s[1]}=={9,10,11}
 assert {1,2}.issubset({s[4]for s in read('door')})
 for n,k in [('altar',72),('chest',73),('spell0',67)]:assert any(s[2]==k and s[3]for s in read(n))
 assert any(s[1] and s[3] for s in read('stack'))
 assert read('end')[-1][8]&16
 vals=[pcm('gain%d'%i)[-250000:].std()for i in (1,5,10)]
 assert 0<vals[0]<vals[1]<vals[2];print('volume RMS',vals)
 print('PASS')
if __name__=='__main__':cues()
