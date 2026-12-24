from names import *
from original import fetch
from scipy.signal import resample_poly
import wave,io,numpy as np
def audio(b):
 # Preserve IDs 9 and 10, append new entries after the 48 existing slots.
 slots=[(0x1ffe700+i*1600,1600)for i in range(4)]+[(0x1d0660+17068+i*2000,2000)for i in range(2)]+[(0x1f96b0+25592,2320),(0x1f96b0+28712,1696),(0x1f7648+3992,1920),(0x204d30+3992,1920),(0x1d0660+11376,1856)]
 groups=[('axe',[53,54,55,56,57,58,86]),('bow',[8,9,10,64,65,66,67,68]),('book',[21,22,103]),('ring',[73,74,75,76,77,88,93,99]),('staf',[11,69,70,71,72,100]),('harm',[13,23,24,25,26,94,98,*range(30,39)]),('sword',[4,5,90,*range(43,53)]),('scrol',[85]),('larm',[12,*range(14,19),27,28,29,92,97]),('shiel',[19,20,39,40,41,42]),('rock',[6,7,59,60,61,62,63,87,89,91,96,101,102])]
 ids=[10]*106;ids[0]=9
 for i,((pos,n),(key,indices)) in enumerate(zip(slots,groups)):
  for j in indices:ids[j]=48+i
  raw=fetch('sfx\\items\\inv'+key+'.wav')
  with wave.open(io.BytesIO(raw))as w:
   assert w.getsampwidth()==1 and w.getnchannels()==1
   x=resample_poly(np.frombuffer(w.readframes(w.getnframes()),np.uint8).astype(float)-128,6144,w.getframerate())
  start=max(0,int(np.argmax(abs(x)>max(abs(x))*.055))-22)
  y=x[start:start+n-96].copy();y-=y.mean()
  y*=min(98/max(abs(y)),23/y.std());y[-144:]*=np.linspace(1,0,144);y[:12]*=np.linspace(0,1,12)
  pcm=np.rint(y).astype(np.int8).tobytes()
  b[pos:pos+n]=pcm.ljust(n,b'\0')
  struct.pack_into('<II',b,0x1ff1180+8*i,(pos-0x18ebf98)&0xffffffff,len(pcm))
 assert [i for i,q in enumerate(ids)if q==10]==[1,2,3,78,79,80,81,82,83,84,95,104,105]
 legacyids=[10,9,10,10,54,49,52,58]
 def branch(a,t,op=0xea000000):return op|(((t-a-8)//4)&0xffffff)
 p=0x1ff0c00
 assert b[p:p+256]==bytes([255])*256 and d[0x1ff1180:0x1ff11d8]==bytes([255])*88
 # r4 is a legacy kind or the live Item pointer. Return the cue ID to the existing playback call.
 stub=[0xe3540008,0x25d40004,0x31a00004,0x3280006a,0xe3500072,0x23a00069,0xe28f1004,0xe7d10000,0xe12fff1e]
 struct.pack_into('<9I',b,p,*stub)
 b[p+36:p+36+114]=bytes(ids+legacyids)
 struct.pack_into("<I",b,0x282a4,branch(0x282a4,p,0xeb000000))
 return ids
if __name__=='__main__':
 b=bytearray(d);audio(b);open('test.gba','wb').write(b)
