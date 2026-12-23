from combat import *
import math,csv
def corridor(b,d):
 for y in range(7,72-d):
  for x in range(7,72):
   if all(b[0x20455+x+80*(y+j)]==1 for j in range(d+1)):return x,y
def case(t):
 k,d=t;f=Path('tests/cls260/ew').read_bytes();x,y=corridor(f,d)
 n='scan26_%d_%d'%t
 cmd='clear '+tp(x,y)+' 24 '+enemy(f,0,10000,k)+' '+tp(x,y)
 cmd+=' '.join(f'w{0x2028a54+j:x}={v*256+128:x}'for j,v in [(0,x),(4,y+d),(16,x),(20,y+d)])
 b=run(n,state(0),cmd+' @start 90 @a 100 @b 180')
 def result(t):
  z=Path('tests',n,t).read_bytes()
  return [round(math.dist([x+.5,y+.5+d],[w(z,0x28a54)/256,w(z,0x28a58)/256]),2),70-w(z,0x28a48)]
 return [k,d,*result('a'),*result('b'),*result('ew')]
with open('r26/ai.csv','w')as out:
 c=csv.writer(out);c.writerow(['kind','tiles','move90','loss90','move190','loss190','move370','loss370'])
 c.writerows(pool(case,[(k,d)for k in [6,10,14,22,30,34]for d in [1,4,8,9,10,11,12]]))
