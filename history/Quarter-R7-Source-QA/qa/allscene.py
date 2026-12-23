from pathlib import Path
import subprocess,concurrent.futures as cf,sys
rom=next(Path('.').glob('*R7.gba')).resolve()
def sample(k):
 p=Path('case'+str(k));(p/'shots').mkdir(exist_ok=True,parents=True)
 args=f"-{Path('paired').resolve()} clear 40 w20375c0=1 w20375ca=29e0 w20375cc=1ce0 b20375ce={k:x} b20375cf=0 w20375c4=0 b20376f4=1 12:40 40"
 subprocess.run([str(Path('../r32/stress').resolve()),str(rom),*args.split()],cwd=p,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,check=True)
 subprocess.run('convert -size 240x160 -depth 8 rgba:shots/12.rgb -alpha off out.png',cwd=p,shell=True)
with cf.ThreadPoolExecutor(5)as pool:list(pool.map(sample,range(1,35)))
