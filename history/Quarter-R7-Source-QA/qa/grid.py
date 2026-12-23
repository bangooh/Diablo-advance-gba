import subprocess,sys,glob,os
args=['../r32/stress',glob.glob('../r6/Diablo*gba')[0],'-/dev/shm/r36/seed0/s1','clear','40']
for i,(x,y) in enumerate([(x,y)for y in [-3,-2,-1,0,1,2,3]for x in [-3,-2,-1,0,1,2,3] if abs(x)+abs(y)>0][:8] if False else [(1,0),(2,1),(0,1),(1,2),(-1,0),(-2,-1),(0,-1),(-1,-2)]):
 a=0x2028a54+40*i
 args.extend([f'w{a:x}={10368+x*256:x}',f'w{a+4:x}={6784+y*256:x}',f'b{a+38:x}=1',f'b{a+29:x}=4',f'b{a+30:x}=0'])
args+=['120','+grid','10:10','40','30:40','60','30:80','60']
subprocess.run(args,stdout=subprocess.DEVNULL,stderr=open('record','w'))
