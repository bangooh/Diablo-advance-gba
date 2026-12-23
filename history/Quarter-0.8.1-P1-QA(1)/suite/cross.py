from game import *
from shutil import copyfile
def cross(i):
 p=Path('legacy%d'%i);p.mkdir(exist_ok=True)
 src=Path('Q%02d'%i)
 copyfile(src/'save.sav',p/'copy.sav')
 env=dict(os.environ,SAVE=str((p/'copy.sav').resolve()))
 (p/'shots').mkdir(exist_ok=True)
 with open(p/'log','w') as log:subprocess.run([str(Path('meter').resolve()),str(lab.rom),*Path('load').read_text().split(),'14:1','430'],cwd=p,env=env,stdout=subprocess.DEVNULL,stderr=log,check=True)
 m=(p/'ew').read_bytes()
 old=(src/'before').read_bytes()
 assert m[0x26604:0x26624]==old[0x26604:0x26624] and m[0x29794:0x29a80]==old[0x29794:0x29a80] and m[0x29a98]==old[0x29a98],i
with ThreadPoolExecutor(4) as pool:list(pool.map(cross,range(16)))
print('P0 to P1: 16 PASS')
