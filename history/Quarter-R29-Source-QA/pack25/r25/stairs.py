from check import *
def test(i):
 n='steps25_'+str(i)
 b=run(n,i,'clear down 25 @before 16:1 90 ready 130')
 a=read(n,'before');x,y=w(a,0x25f98),w(a,0x25f94)
 r=[i,b[0x29a98]+1]
 for key in ('1','11','21'):
  z=run(n+'_'+key,i,'clear down 25 '+fake(0,x+(120 if i==14 else 200),y,0,3000,30,0)+' 20 @before 16:'+key+' 90 ready 130')
  r.append(z[0x29a98]+1)
 return r
print('floor,A_clear,A_enemy,right_A_enemy,left_A_enemy')
for r in pool(test,range(1,16)):print(*r,sep=',')
