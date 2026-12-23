from route import *
d=' clear down 20 16:1 80 ready 30'
u=d.replace('down','up')
flags+=' w2026612=301'
portal=' clear w2026634=2000 w2026636=2500 w2026638=1 w2039f84=1 w2039fa4=2000 w2039fa8=2500 w2025f98=2000 w2025f94=2500 w2032342=20 w2032346=25 28 15:1 80 ready 40 w2025f98=3180 w2025f94=2f80 w2032342=31 w2032346=2f 28 15:1 80 ready 60'
def suite():
 yield 'trip',start+(flags+d)*16+' clear 50 w2025fa8=1 350 15:8 50',None
 yield 'both',start+(flags+d)*16+(flags+u)*16,None
 yield 'tp',start+d+portal,None
 yield 'die',start+d+' down 20 w2028a48=1 1600 16:8 60 16:1 200',None
 yield 'long',start+' 12000 w2029720=2222 30'+save+(' 22 14:1 240'*12),'long.sav'
if __name__=='__main__':
 with ThreadPoolExecutor(5) as pool:list(pool.map(trial,suite()))
