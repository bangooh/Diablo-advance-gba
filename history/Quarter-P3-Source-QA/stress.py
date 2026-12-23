from bench import *
import qa
qa.run.__globals__['Path']=Path
def stress(job):
 n,args,r=job
 p=Path(n);(p/'shots').mkdir(parents=True,exist_ok=True)
 with open(p/'log','w')as f:subprocess.run([str(Path('stress').resolve()),str(r),*args.split()],cwd=p,stdout=subprocess.DEVNULL,stderr=f,check=True,timeout=300)
 lines=(p/'log').read_text().splitlines()
 s=[int(l.split()[1],16) for l in lines if l.startswith('SP ')]
 print(n,measure(n,int(args.split()[-1].split(':')[0])),hex(min(s)),max(int(l.split()[8]) for l in lines if l.startswith('S ')),[l for l in lines if ' hp' in l][-1],flush=True)
with ThreadPoolExecutor(4)as pool:
 list(pool.map(stress,[(tag+'guard','-../../p1/map/s16 w2028a48=7000'+pos(55,60)+' 1800:1',r) for tag,r in [('P2',Path('base.gba').resolve()),('P3',rom)]]+[(n+'stress',args.replace('600:1','36000:1'),rom) for n,args in jobs() if n in ['mob8']]+[('loop',start+' 36000',rom)]))
