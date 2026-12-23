from long import *
a=' 14:1 55'
b=' 14:2 55'
n=' 14:80 20'
shop=start+' w2029720=2710 '+loc(0)
def extra():
 yield 'victory',start+(flags+d)*16+' boss 30'+(' 28:1 35'*9)+' 650 15:8 60',[-3,-1]
 yield 'death',start+d+' down 20 w2028a48=1 1600 16:8 60 16:40 50'+n*2+a*2+' 180', [25,-8,-6,-4,-1]
 yield 'sell',shop+n+a*3+b*2+n*2+a*3+b*3,[-11,-9,-7,-1]
 yield 'repair',shop+' w2029794=404 '+n*4+a*3+b*3,[-11,-9,-7,-1]
 yield 'full',shop+''.join(f' w{0x2029794+16*j:x}=1804' for j in range(1,47))+n+a*3+b*3,[-11,-9,-7,-1]
 yield 'heal',start+' w2028a48=10 '+loc(6)+' 60',[20,-1]
 yield 'repeat',shop+n+(a+' 15:2 32')*25+' 15:2 55',[-5,-1]
 yield 'inv',start+' 15:8 30 15:10 60',[-2,-1]
def job(t):run(*t)
with ThreadPoolExecutor(5) as pool:list(pool.map(job,extra()))
