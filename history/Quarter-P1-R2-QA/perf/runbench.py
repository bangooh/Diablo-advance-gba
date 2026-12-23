from stats import *
import lab
lab.rom=next(Path('.').glob('*R2.gba')).resolve()
if __name__=='__main__':
 many(bench('opt'))
 for j,_ in bench('opt'):print(j,stats(j.replace('opt','fast')),stats(j))
