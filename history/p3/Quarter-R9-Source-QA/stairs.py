from tex import *
import reference as src
from sound import audio
from scipy.ndimage import map_coordinates
from scipy.spatial import cKDTree
def stairs(b):
 # Project the original L1 side and cap faces into the engine's 32x80 UV map.
 rgb=src.pal[src.ref].astype(float)
 def sample(x,y):
  return np.stack([map_coordinates(rgb[:,:,c],[y,x],order=1)for c in range(3)],axis=-1)
 y,x=np.indices((80,32))
 u=x*1.72;v=y*.366
 face=sample(208+u,235-u*.5+v)
 un=(x+.5)*.45;vn=(y+.5)*.85
 cap=sample(190+un+vn,226+un*.5-vn*.5)
 def tone(t,avg,contrast):
  l=t.mean(2);return avg+np.clip((l-np.median(l))*contrast,-40,36)
 side=tone(face,85,1.45)
 top=tone(cap,105,1.42)
 # Narrow joints, with worn highlights on the stone edges
 side+=np.choose(y%20,[ -19,9]+[0]*18)
 side-=np.where((x+((y//20)%2)*12)%32==0,16,0)
 side+=np.where(y<5,12,0)
 top+=np.where((y%20)==0,-24,np.where(y%20==1,10,0))
 top+=np.where((x<2)|(x>=30),10,0)
 allowed=np.where((np.ptp(pal.astype(int),axis=1)<22)&(np.arange(256)<168))[0]
 tree=cKDTree(pal[allowed])
 for idx,t in [(17,side),(18,top)]:
  for j in range(16):
   a=int(val[idx])+2560*j
   target=t[:,:,None]*np.array([.95,.98,1.06])*(1-j/16)
   texels=allowed[tree.query(target)[1]].astype('u1')
   b[a:a+2560]=texels.tobytes()
if __name__=='__main__':
 import hashlib
 b=bytearray(d)
 assert hashlib.sha256(d).hexdigest()=='56a215583dff977a2454a070c2449ddab683f5bd3ee23c7d5044d87961565ccd'
 audio(b);stairs(b)
 # The descent draws its first step separately. Increase shade only in steps 2-8.
 at=0x1ff0d00
 def jump(x,y):return 0xea000000|(((y-x-8)//4)&0xffffff)
 assert struct.unpack_from('<I',b,0x5f404)[0]==0xe3a00012
 assert b[at:at+24]==bytes([255])*24
 struct.pack_into('<I',b,0x5f404,jump(0x5f404,at))
 struct.pack_into('<6I',b,at,0xe358000f,0x32888001,0xe359000f,0x32899001,0xe3a00012,jump(at+20,0x5f408))
 assert len(b)==0x2000000
 Path('Diablo-Quarter-v0.8.1-P3-R9.gba').write_bytes(b)
 print(hashlib.sha256(b).hexdigest())
