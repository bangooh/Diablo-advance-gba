import sys,csv,concurrent.futures as cf,subprocess,collections
from pathlib import Path
from hashlib import sha256
root=Path('/dev/shm/r359/cold')
def pos(p,i):
 b=(p/f'f{i}').read_bytes()
 rd=lambda a:int.from_bytes(b[a:a+4],'little')
 mobs=[(rd(a)//256,rd(a+4)//256)for a in range(0x28a54,0x28a54+40*80,40) if rd(a+24)&65535]
 near=lambda xy:sum((x-xy[0])**2+(y-xy[1])**2<36 for x,y in mobs)
 xy=max(mobs,key=near)
 return (*xy,near(xy),sha256(b[0x28a54:0x28a54+40*80]).hexdigest()[:10])
rom=sys.argv[1]
def sim(job):
 s,i,m=job;p=root/f'seed{s}';x,y,n,_=pos(p,i)if i else(17,55,0,None)
 snap=p/f's{i}'if i else Path('tests/town/s')
 if rom=="r30":snap=Path(str(snap)+".30")
 log=subprocess.check_output(['work/meter',rom+'.gba',str(snap),str(m),str(x),str(y)],stderr=subprocess.DEVNULL)
 t=[list(map(int,a.split()))for a in log.splitlines() if a[:1].isdigit() or a.startswith(b'-1 ')]
 assert len(t)==601
 changes=[j for j in range(1,len(t))if t[j][1]!=t[j-1][1]]
 gaps=[b-a for a,b in zip([0]+changes,changes+[600])]
 hist=collections.Counter(k[14]//256*256 for k in t)
 Path('work/'+rom+'_%d_%d_%d.txt'%job).write_bytes(log)
 return [s,i,m,n,t[-1][2]-t[0][2],len(changes),max(gaps),max(a[13]for a in t),sum(a[13]==0 for a in t),t[-1][6],t[-1][7],len(set(tuple(a[3:5])for a in t)),*[hex(k)+'/'+str(v)for k,v in hist.most_common(5)]]
if __name__=='__main__':
 jobs=[(0,0,1),(0,0,3)]+[(s,i,m)for m in [2,1,3]for s in ([0,7,17] if m!=3 else [0])for i in range(1,17)]
 with cf.ThreadPoolExecutor(5)as ex,open('work/'+rom+'.csv','w')as f:
  w=csv.writer(f);w.writerow('seed floor mode neighbors updates changes maxgap peak silent town map positions pc1 pc2 pc3 pc4 pc5'.split())
  for r in ex.map(sim,jobs):w.writerow(r);f.flush()
