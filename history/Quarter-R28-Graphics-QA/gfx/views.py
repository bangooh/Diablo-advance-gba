from lab import *
def yaw(a):return f' w2028a4c={a*32:x} b20376f4=1 40 '
def capture(n,s,cmd,rom='r28.gba'):
 b=run('gfx'+n,s,cmd+''.join(yaw(a) for a in range(8)),rom)
 p=Path('tests/gfx'+n)
 pics=sorted(p.glob('[0-9]*.png'),key=lambda x:int(x.stem))[-8:]
 out=Image.new('RGB',(960,320))
 for j,z in enumerate(pics):out.paste(Image.open(z),(j%4*240,j//4*160))
 out.save('gfx/'+n+'.png')
 return b
def step(t):
 i,k=t
 capture(k+str(i),i,'clear 30 clear '+k)
if __name__=='__main__':pool(step,[(i,k)for i in range(1,17) for k in ('up','down')if i<16 or k=='up'])
