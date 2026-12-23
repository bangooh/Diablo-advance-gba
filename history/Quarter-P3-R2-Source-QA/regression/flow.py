from pathlib import Path
from inspectq import *
import subprocess,os
rom=next(Path('.').glob('*P3-R2.gba')).resolve()
start=Path('start').read_text().strip()
a=' 15:1 65';back=' 15:2 60';down=' 14:80 30'
def run(name,args,custom=False,save=None):
 p=Path(name);(p/'shots').mkdir(parents=True,exist_ok=True)
 env=os.environ.copy()
 if save:env['SAVE']=str(Path(save).resolve())
 r=subprocess.run([str(Path('test').resolve()),str(Path('override.gba').resolve() if custom else rom),*args.split()],env=env,cwd=p,stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,timeout=120)
 (p/'log').write_bytes(r.stderr);r.check_returncode()
 return (p/'ew').read_bytes()
def info(mem):
 def w(o):return int.from_bytes(mem[o:o+4],'little')
 q=mem[0x26604:0x26624].hex()[1::2]
 mobs=[(i,mem[p+28],w(p)//256,w(p+4)//256)for i in range(80) if (p:=0x28a54+40*i) and w(p+24)&65535 and (i>=77 or mem[p+28]>=96)]
 obj=[struct.unpack_from('<hhBBBB',mem,0x375ca+i*8) for i in range(min(w(0x375c0),128))]
 return q,mobs,[(i,x//256,y//256,k,t) for i,(x,y,k,t,v,z) in enumerate(obj) if k>=8]
if __name__=='__main__':
 args=start+' '+ ' '.join('b%x=1'%(0x2026604+i)for i in range(16))+' 20 +t @town'
 for i in range(1,17):
  args+=' clear b202661b=3 b202661f=1 b2026623=3 b2026613=3 down 20 16:1 80 ready 30 +s%d @f%d'%(i,i)
 run('map',args)
