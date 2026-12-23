from shops import *
from concurrent.futures import ThreadPoolExecutor
d=' clear down 20 16:1 260';u=' clear up 20 16:1 260'
flags=' w202661a=300 w202661e=100 w2026622=300'
save=' '+Path('save').read_text()
load=Path('load').read_text()+' 14:1 180'
def cases():
 yield 'floors',start+(flags+d)*17,None
 yield 'return',start+(flags+d)*5+u*5,None
 yield 'dsave',start+d*2+' clear w2029720=1234 w2028a48=34 w202660a=1 30'+save,'d.sav'
 yield 'tsave',start+' w2029720=2710 '+loc(0)+' 12:80 20 12:1 55 14:1 55 14:1 55'+' 15:2 50'*3+save,'t.sav'
 yield 'dead',start+d+'  clear down 20 2500 14:8 50',None
def trial(c):
 t,args,s=c
 run(t,args,[-2,-1],s)
 if s:run(t+'load',load,[-2,-1],s)
if __name__=='__main__':
 with ThreadPoolExecutor(5) as pool:list(pool.map(trial,cases()))
