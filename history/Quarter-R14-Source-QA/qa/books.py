from show import *
def capture(job):
 s,angle,used=job
 b=np.fromfile(root/f'seed{s}/f8','u1');x,z=props(b)[0];x+=2;z+=angle
 p=Path(f'books/{s}-{angle}-{used}');(p/'shots').mkdir(exist_ok=True,parents=True)
 args=f'-{root}/seed{s}/s8 clear 40 clear w20375c4={used} w2025f98={256*x+128:x} w2025f94={256*z+128:x} w2032342={x:x} w2032346={z:x} w2028a4c={192-angle*8:x} b20376f4=1 5:0 65'
 subprocess.run([str(Path('../r32/stress').resolve()),str(rom.resolve()),*args.split()],cwd=p,stdout=subprocess.DEVNULL,stderr=(p/'log').open('w'),check=True)
 last=max((p/'shots').glob('*.rgb'),key=lambda x:int(x.stem))
 subprocess.run(['convert','-size','240x160','-depth','8','rgba:'+str(last.resolve()),'-alpha','off','-crop','240x112+0+0','+repage','out.png'],cwd=p,check=True)
with cf.ThreadPoolExecutor(5)as pool:list(pool.map(capture,[(s,a,b) for s in [0,7,17] for a in [-2,-1,0,1,2] for b in (0,1)]))
