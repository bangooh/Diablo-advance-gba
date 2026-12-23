from lab import *
def w(b,i):return int.from_bytes(b[i:i+2],'little')
def mob(j):return 0x28a54+40*j
def corpses(b):return [(j,w(b,i+18))for j in range(80)if (i:=mob(j))and b[i+38]==2]
def fake(j,x,y,t,h=0,k=30,flag=2):
 i=0x2000000+mob(j)
 return f' w{i:x}={x:x} w{i+4:x}={y:x} w{i+16:x}={x:x} w{i+20:x}={y:x} w{i+18:x}={t:x} w{i+24:x}={h:x} b{i+28:x}={k:x} b{i+29:x}={0 if h else 4} b{i+38:x}={flag:x} '
def read(n,name):return (Path('tests')/n/name).read_bytes()
if __name__=='__main__':
 b=run('down25',1,'clear down 30 @before 16:1 90 ready 120')
 a=read('down25','before');x,y=w(a,0x25f98),w(a,0x25f94)
 print(x,y,b[0x29a98]+1)
 for k in (0,1):
  s='clear down 20 '+''.join(fake(j,x+40*j,y,200 if j==4 else 900,k=96 if j==4 and k else 30,flag=0 if j==8 else 2)+f' w{0x203aa2a+2*j:x}={65531+j&65535:x} ' for j in range(9))+' w203aa28=3 140'
  b=run('cap25'+str(k),1,s)
  print(corpses(b))
 for key in ('1','11','21'):
  b=run('choice25'+key,1,'clear down 20 '+fake(0,x+200,y,0,3000,30,0)+' 20 @before 16:'+key+' 90 ready 120')
  print(key,b[0x29a98]+1,w(b,mob(0)+24),w(b,0x28a48))
