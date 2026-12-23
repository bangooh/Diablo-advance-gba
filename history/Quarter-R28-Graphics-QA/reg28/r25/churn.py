from check import *
n='churn25'
a=read('down25','before');x,y=w(a,0x25f98),w(a,0x25f94)
cmd='clear down 20 '
for l in range(40):
 cmd+=''.join(fake(l%6*12+j,x+(j%4-2)*110,y+(j//4-1)*120,0,0,30,0)for j in range(12))
 cmd+=f' 150 @a{l} 68:200 65:10 68:100 65:20 80 @z{l} down 20 '
run(n,1,cmd+' 3800')
for j in range(40):
 for p in 'az':
  b=read(n,p+str(j));c=corpses(b);print(j,p,len(c),w(b,0x3aa28),w(b,0x28a4c),w(b,0x25f98))
  assert len(c)==8
assert not corpses(read(n,'ew'))
