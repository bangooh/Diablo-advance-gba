import csv,collections
def expected(i,p,m,l,seed):
 def roll(n):
  nonlocal seed
  seed=(seed*1664525+1013904223)&0xffffffff
  return (seed>>8)%n
 def scale(d):
  for _ in range(l):d+=d//8
  return min(d,65535)
 if i==1:return roll(10)+m//8+l+1
 if i==31:return roll(10)+p+9
 if i in (12,29):return scale(2*(p+roll(10)+roll(10))+4)//(2 if i==29 else 1)
 if i==35:return m//2+3*l-m//8
 if i in (3,14):return roll(p)+roll(p)+2
 if i==30:return roll(m//4)+1
 if i==18:return scale((sum(roll(6)for _ in range(5))+p+5)//2)
 if i==13:return scale(roll(10)+p//2+1)
 if i==6:return roll(10)+roll(10)+p+2
 if i==20:return (3*(roll(p)+roll(2)+2))//2
 if i==15:return roll(10)+p+1
 if i==24:return sum(roll(6)+1 for _ in range(p))
 if i==4:return scale(sum(roll(20)+1 for _ in range(p+1)))*3//2
 return 0
bad=collections.Counter();first={};c=collections.Counter()
for row in list(csv.reader(open('p27/power.csv')))[1:]:
 i,p,m,l,s,d=map(int,row)
 v=expected(i,p,m,l,s)
 if v or d:c[i]+=1
 if v!=d:bad[i]+=1;first.setdefault(i,(p,m,l,s,d,v))
print(sum(c.values()),len(c),bad,first)
