from lines import *
import csv
def review(name,rom):
 count=collections.Counter()
 with open(name+'.csv','w')as fp:
  w=csv.writer(fp);w.writerow('table frame offset 3x3 5x5 thin_lines'.split())
  from itertools import chain
  for t,i,a,p in chain(((t,i,a,p)for t,i,a,l,r,p in blocks(rom)),raw(rom)):
   g,v=groups(p);z=lines(p)
   nums=[int((g&(v==1)).sum()),int(strict(p).sum()),int(z.sum())]
   if any(nums):w.writerow([hex(t),i,hex(a),*nums])
   for j,n in enumerate(nums):count[t,j]+=n
 print(name,[(hex(t),*[count[t,j]for j in range(3)])for t in sorted(set(a for a,j in count))])
review('before',d);review('after',Path('r31.gba').read_bytes())
