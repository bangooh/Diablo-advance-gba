from realportal import *
def test(i):
 x,y=[(32,36),(33,35),(30,34),(27,34),(25,33)][i]
 def loc(x,y):return f' w2025f98={x*256+128:x} w2025f94={y*256+128:x} w2032342={x:x} w2032346={y:x} 35'
 init=buy+d+' clear'+loc(x,y)+' 14:8 30 14:10 55 15:100 65'+a
 run('cast%d'%i,init,[-1])
 import struct
 x,y=struct.unpack_from('<HH',Path('cast%d/ew'%i).read_bytes(),0x26634)
 tp=' 15:1 80 ready 55'
 run('test%d'%i,init+loc(x>>8,y>>8)+tp*2+loc(49,47)+tp,[61,68,72,-1])
with ThreadPoolExecutor(5) as pool:list(pool.map(test,range(5)))
