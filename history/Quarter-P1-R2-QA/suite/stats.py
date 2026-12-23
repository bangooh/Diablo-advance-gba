from bench import *
def stats(s):
 r=rows(s)[-600:]
 frames=[i for i in range(1,len(r)) if r[i][2]!=r[i-1][2]]
 return len(frames),max([j-i for i,j in zip(frames,frames[1:])]+[0]),r[-1][3]
if __name__=='__main__':
 pc=collections.Counter()
 for s,_ in bench('base'):
  if not Path(s+'/ew').exists():continue
  print(s,stats(s))
  pc.update(x//256*256 for x,*_ in rows(s)[-600:])
 print([(hex(k),v)for k,v in pc.most_common(18)])
