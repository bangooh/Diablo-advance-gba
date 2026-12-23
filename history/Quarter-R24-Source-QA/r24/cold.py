from pathlib import Path
import concurrent.futures as cf,subprocess
work=Path("/dev/shm/r324")
rom=next(Path(".").glob("*R24.gba"))
root=work/"cold"
import sys
def generate(seed):
 p=root/f'seed{seed}'
 (p/'shots').mkdir(parents=True,exist_ok=True)
 start=Path('../r32/start').read_text().strip().replace('160 ',str(160+seed)+' ')
 args=start+' '+' '.join('b%x=1'%(0x2026604+i)for i in range(16))+' 20'
 for i in range(1,17):
  args+=' clear b202661b=3 b202661f=1 b2026623=3 b2026613=3 down 20 16:1 80 ready 30 +s%d @f%d'%(i,i)
 with (p/'log').open('w')as log:subprocess.run([str(Path('../r32/stress').resolve()),str(rom.resolve()),*args.split()],cwd=p,stdout=subprocess.DEVNULL,stderr=log,check=True)
 for i in range(1,17):
  b=(p/f'f{i}').read_bytes()
  assert int.from_bytes(b[0x29a98:0x29a9c],'little')==i-1,(seed,i)
if __name__=='__main__':
 with cf.ThreadPoolExecutor(4)as pool:list(pool.map(generate,[0,7,17]))
