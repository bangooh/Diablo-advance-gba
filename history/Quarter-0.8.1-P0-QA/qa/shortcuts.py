from long import *
openmenu=' down 20 14:1 40'
pick=' 16:1 90 ready 50'
n=' 14:80 25'
def check(i):
 prefix=start+' w2026624=1111'+openmenu
 run('shortcut%d'%i,prefix+n*i+pick,[19,19+i*2,-1])
with ThreadPoolExecutor(4) as pool:list(pool.map(check,range(4)))
run('cancel',start+' w2026624=11'+openmenu+n*2+' 15:2 50 14:8 30',[19,23,25,27])
run('gate',start+d*3+' clear 250'+d+' clear 300'+d+' clear 100',[-1])
# Unlock by walking the stairs in both directions. No visited flags written.
run('unlock',start+(flags+d)*5+u*5+save,[-1],'unlocked.sav')
run('unlockload',load+openmenu+n+pick,[-6,-5,-1],'unlocked.sav')
