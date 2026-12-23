from pathlib import Path
import struct,subprocess,concurrent.futures as cf,os
from PIL import Image
root=Path('/dev/shm/r359/cold/seed0')
def props(b):
 return [(k,b[i+1],b[i+3],b[i+4],b[i+5]) for k in range(min(128,b[0x375c0])) if(i:=0x375ca+8*k)]
def enemies(b):
 return [(k,b[i+1],b[i+5],b[i+28])for k in range(80)if (i:=0x28a54+40*k) and b[i+28]>=85 and b[i+24:i+26]!=bytes(2)]
def f(i):return (root/f'f{i}').read_bytes()
def tp(x,y):return f' w2025f98={x*256+128:x} w2025f94={y*256+128:x} w2032342={x:x} w2032346={y:x} '
def run(n,s,cmd,rom='r30.gba',save=None):
 p=Path('tests')/n;(p/'shots').mkdir(exist_ok=True,parents=True)
 a=(['-'+str((root/f's{s}.30' if type(s)==int else Path(s)).resolve())] if s else [])+cmd.split()
 env=dict(os.environ)
 if save:env['SAVE']=str(Path(save).resolve())
 subprocess.run([str(Path('r32/stress').resolve()),str(Path(rom).resolve()),*a],cwd=p,env=env,check=True,stderr=(p/'log').open('w'),stdout=subprocess.DEVNULL)
 for j,k in enumerate(sorted((p/'shots').glob('*.rgb'),key=lambda z:int(z.stem))):
  im=Image.frombytes('RGBA',(240,160),k.read_bytes()).convert('RGB')
  im.save(p/f'{j}.png')
 im.save(p/'end.png')
 return (p/'ew').read_bytes()
def pool(func,jobs):
 with cf.ThreadPoolExecutor(6)as ex:return list(ex.map(func,jobs))
if __name__=='__main__':
 for i in range(1,17):
  b=f(i);print(i,b[0x375c0],[(x,y,k,t)for _,x,y,k,t in props(b) if k>34],enemies(b)[:6])
