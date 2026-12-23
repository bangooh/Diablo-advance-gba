from check import *
os.environ['HOLDHP']='1'
n='long25'
a=read('down25','before');x,y=w(a,0x25f98),w(a,0x25f94)
cmd='clear down 20 w2028a48=7000 '
for l in range(60):
 cmd+=''.join(fake(j,x+(-1 if j%2 else 1)*(140+j*10),y+((j%3)-1)*115,0,1,30,0)for j in range(12))
 cmd+=f' 440:1 @a{l} 45:200 30 45:100 40:40 40:80 160 @z{l} down 20 '
run(n,1,cmd)
