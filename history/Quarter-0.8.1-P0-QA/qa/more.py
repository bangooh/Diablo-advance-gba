from long import *
a=' 14:1 65';b=' 15:2 55';n=' 14:80 25'
def cases():
 yield 'poor',start+loc(0)+n+a*3+b*3,[-7,-1]
 yield 'wirt',start+' w2029720=7530 '+loc(5)+n+a*4,[-7,-5,-3,-1]
 yield 'witch',start+' w2029720=2710 '+loc(3)+n+a*3+b*2+n*2+a*3+b*3,[-9,-7,-1]
 yield 'healer',start+' w2028a48=5 '+loc(6)+' 30'+n+a*3,[-7,-3,-1]
 yield 'closed',start+d+' clear w2025f98=1580 w2025f94=2380 w2032342=15 w2032346=23 25 100:10 30',[-1]
 yield 'wall',start+d+' clear w2025f98=1680 w2025f94=2380 w2032342=16 w2032346=23 25 100:40 30',[-1]
 yield 'normal',start+d+' down 20 1600 16:8 60',[-3,-1]
with ThreadPoolExecutor(4) as pool:list(pool.map(lambda t:run(*t),cases()))
