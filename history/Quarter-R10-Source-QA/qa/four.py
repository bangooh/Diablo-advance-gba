from pathlib import Path
import subprocess as sp,concurrent.futures as cf,sys,re,math
root=Path('/dev/shm/r38/cold/seed0')
coords=[tuple(int(n,16)for n in p)for p in re.findall(r'stairs down (\w+) (\w+)',(root/'log').read_text())]
def shot(arg):
 k,yaw=arg
 p=Path(f'{sys.argv[2]}/{k}-{yaw}');(p/'shots').mkdir(exist_ok=True,parents=True)
 if sys.argv[3]=='stairs':
  x,y=coords[k]; y-=200
  r=610
  state=root/f's{k}'
  obj='w20375c0=0'
 else:
  state=Path('../r8/paired').resolve();x,y=0x2980,0x1c80;r=256
  obj=f'w20375c0=1 w20375ca={x:x} w20375cc={y:x} b20375ce={k:x} b20375cf=0 w20375c4=0 b202661d={sys.argv[4]}'
 a=yaw*math.pi/128
 x-=round(r*math.sin(a));y-=round(r*math.cos(a))
 if sys.argv[3]=="props":x-=round(256*math.cos(a));y+=round(256*math.sin(a))
 args=f'-{state} clear 40 clear {obj} w2025f98={x:x} w2025f94={y:x} w2032342={x>>8:x} w2032346={y>>8:x} w2028a4c={yaw:x} b20376f4=1 5:0 65'
 sp.run([str(Path('../r32/stress').resolve()),str(Path(sys.argv[1]).resolve()),*args.split()],cwd=p,stdout=sp.DEVNULL,stderr=(p/'log').open('w'),check=True)
 last=max((p/'shots').glob('*.rgb'),key=lambda x:int(x.stem))
 sp.run(['convert','-size','240x160','-depth','8','rgba:'+str(last.resolve()),'-alpha','off','-crop','240x112+0+0','+repage','out.png'],cwd=p,check=True)
with cf.ThreadPoolExecutor(6) as ex:list(ex.map(shot,[(k,int(y))for k in ([1,5,9,13]if sys.argv[3]=='stairs'else [23])for y in [0]]))
