from savecheck import *
def seed(i):
 x=run('seed%d'%i,start.replace('160 ',str(160+i)+' '))[0x26604:0x26624]
 print(i,x.hex()[1::2],flush=True)
with ThreadPoolExecutor(4) as pool:list(pool.map(seed,range(18)))
