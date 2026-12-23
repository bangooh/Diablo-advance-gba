from long import *
a=' 16:1 80';n=' 14:80 25'
def pos(x,y):return f' w2025f98={x*256+128:x} w2025f94={y*256+128:x} w2032342={x:x} w2032346={y:x} 25'
def checks():
 yield 'charge',start.replace('16:0','16:40')+' w2029720=2710 w2029798=2804 '+loc(3)+n*3+a*3,[-5,-3,-1]
 yield 'through',start+d+' clear '+pos(21,35)+a+' 90:10 20',[-5,-3,-1]
 yield 'collision',start+d+' clear '+''.join(pos(21,35)+f' 65:{key} 15' for key in ['10','20','40','80']),[-1]
 yield 'dooragain',start+d+' clear '+pos(21,35)+a*2,[-5,-3,-1]
 yield 'base',start+d+' clear 30',[-1]
 yield 'slotgear',start+' w2029720=2710 '+loc(0)+n+a*3+' 15:2 55'*3+save,[-1],'equipment.sav'
with ThreadPoolExecutor(5) as pool:list(pool.map(lambda t:run(*t),checks()))
run('gearreload',load+' 15:8 30 15:10 75',[-1],'equipment.sav')
