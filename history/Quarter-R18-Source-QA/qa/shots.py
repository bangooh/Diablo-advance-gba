from scenes import *
jobs=[(22,15),(22,9),(26,15),(17,11),(24,9),(22,14),(34,44),(36,34),(19,40),(27,35),(18,30),(37,34)]
def shot(i):
 return go('q%02d'%i,Path('lake/s').resolve() if i<24 else root/'seed0/s10',*jobs[i//4],64*(i%4))
with cf.ThreadPoolExecutor(6)as pool:list(pool.map(shot,range(len(jobs)*4)))
