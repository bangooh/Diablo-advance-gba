from summary import *
def replay(t):
 s,i=t
 q=work/f'seed{s}'
 prev=q/f'old{i}-1'
 if not prev.exists():prev=root/f'seed{s}/{i}-1'
 def path(f):
  return np.array([list(map(int,l.split()))for l in f.open() if l[0].isdigit()])
 old=path(prev)
 key=q/f'{i}.keys'
 key.write_bytes(bytes(old[:,12].astype('uint8')))
 snap=q/f's{i}-1.sav'
 if (work/f'sync/{s}-{i}/new').exists():snap=work/f'sync/{s}-{i}/new'
 dst=q/f'play{i}'
 with dst.open('w')as out:subprocess.run(['./replay',str(rom),str(snap),'1','0','0',str(key)],check=True,stdout=out,stderr=subprocess.DEVNULL)
 new=path(dst)
 assert (old[:,12]==new[:,12]).all()
 x,y=stat(prev,i)[0],stat(dst,i)[0]
 return [i,{0:'A',7:'B',17:'C'}[s],x,y,round(100*(y/x-1),2),round(np.linalg.norm(old[-1,3:5]-new[-1,3:5])/256,2)]
with cf.ThreadPoolExecutor(6)as pool:rows=list(pool.map(replay,[(s,i)for i in range(1,17) for s in [0,7,17]]))
with open('replay.csv','w',encoding='utf-8-sig')as f:
 w=csv.writer(f);w.writerow(['층','배치','R2화면변화','R3고정입력화면변화','변화율(%)','최종위치차이(칸)']);w.writerows(rows)
print(sum(r[2]for r in rows),sum(r[3]for r in rows),sorted(rows,key=lambda r:r[4])[:4])
