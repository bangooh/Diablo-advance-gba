from qa import *
import csv,shutil
def tasks():
 for tag,src in [('P3',Path('base.gba').resolve()),('R2',rom)]:
  for n,args in jobs():
   if n.startswith('mob'):
    f=int(n[3:])
    if tag=='P3':yield tag+n,args,src
    if f in (8,9,10,12,16):
     yield tag+'long'+str(f),args.replace('600:1','1800:1'),src
  for n,args in [('town','-../../p1/map/t 600:10'),('doorway','-../../p1/map/s1 clear'+pos(21,35)+' 16:1 80 120:40 120:80 120:40 120:80'),('church','-../../p1/map/t'+pos(16,55)+' 600'),('floor16_control','-../../p1/map/s16 w2028a48=7000'+pos(48,96)+' 600:1')]:
   yield tag+n,args,src
def measure(n,count):
 x=[l.split() for l in Path(n+'/log').read_text().splitlines() if l.startswith('P ')][-count:]
 assert len(x)==count and all(int(r[4])>0 for r in x)
 t=[i for i in range(1,count) if x[i][3]!=x[i-1][3]]
 return len(t),max(j-i for i,j in zip(t,t[1:]))
if __name__=='__main__':
 many(tasks())
 with open('perf.csv','w') as f:
  w=csv.writer(f);w.writerow('scene frames P3 R2 oldGap newGap changePercent'.split())
  for name,args,r in tasks():
   if not name.startswith('P3'):continue
   k=name[2:]; count=1800 if k.startswith('long') else 480 if k=='doorway' else 600
   a,c=measure(name,count);b,d=measure(k if k.startswith('mob') else 'R2'+k,count)
   w.writerow([k,count,a,b,c,d,round((b/a-1)*100,2)])
