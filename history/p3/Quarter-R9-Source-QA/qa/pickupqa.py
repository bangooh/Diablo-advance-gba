from pathlib import Path
from sound import audio,d,items,legacy
import concurrent.futures as cf,subprocess,os,sys,numpy as np,struct
ids=audio(bytearray(d))
rom=Path(sys.argv[1]).resolve()
def test(arg):
 group,i=arg
 kind=i if group=='legacy' else 8
 key=ids[i] if kind==8 else [0,9,10,10,54,49,52,58][i]
 p=Path('pickup')/f'{group}{i}';(p/'shots').mkdir(parents=True,exist_ok=True)
 args=f"-{Path('../r8/paired').resolve()} clear w3007114=0 40 w203a0c0=1 w2039fb0=2880 w2039fb2=1a90 w2039fb4=4 w2039fb6={3072+kind:x} w203a0fc={i:x} b203a0f8=1 10 15:1 90"
 q=subprocess.run([str(Path('attack').resolve()),str(rom),*args.split()],cwd=p,stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,check=True)
 ew=(p/'ew').read_bytes()
 vals=[int(l.split()[5])for l in q.stderr.splitlines()if l.startswith(b'S ')]
 pcm=np.fromfile(p/'audio.raw','<i2')
 peak=max(abs(pcm[pcm.size*50//155:]))
 inv=[ew[k]for k in range(0x297a4,0x29a74,16)]
 return (group,i,legacy[i]if group=='legacy'else items[i],key,vals[-1],peak,ew[0x39fb6],int(i in inv),('PASS' if key in vals and peak and not ew[0x39fb6]else 'CHECK'))
with cf.ThreadPoolExecutor(6)as pool:
 for row in pool.map(test,[('legacy',i)for i in range(1,8)]+[('item',i)for i in range(1,105)]):print(*row,sep=',',flush=True)
