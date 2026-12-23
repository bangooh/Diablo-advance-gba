from lab import *
def dense(f):
 m=Path('map/f%d'%f).read_bytes()
 mobs=[(rd(m,p)//256,rd(m,p+4)//256)for p in range(0x28a54,0x28a54+40*80,40) if rd(m,p+24)&65535]
 return max(mobs,key=lambda xy:sum((x-xy[0])**2+(y-xy[1])**2<36 for x,y in mobs))
def bench(tag):
 yield tag+'T',load(0)+' 600:10'
 for f in range(1,17):
  yield tag+str(f),load(f)+' w2028a48=7000'+pos(*dense(f))+' 600:1'
if __name__=='__main__':
 many(bench('base'))
