from cold import work,rom,Path,subprocess
import os
p=work/'save'
(p/'shots').mkdir(exist_ok=True,parents=True)
sav=p/'temp.sav'
sav.unlink(missing_ok=True)
def test(cmd):
 subprocess.run([str(Path('../r32/stress').resolve()),str(rom.resolve()),*cmd.split()],cwd=p,env=dict(os.environ,SAVE=str(sav)),stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,check=True)
 return (p/'ew').read_bytes()
def keys(name):return Path('../r32/regression',name).read_text().strip()
test(keys('start')+' 90 @before '+keys('save')+' 150')
a=(p/'before').read_bytes()
b=test(keys('load')+' 14:1 430')
for t in [a,b]:print(t[0x26604:0x26624].hex(),t[0x25f70],t[0x29a98],t[0x29794:0x29a80:16].hex(),t[0x3a0dd])
print(sav.stat().st_size,len(set(sav.read_bytes())))
assert sav.stat().st_size==131072 and len(set(sav.read_bytes()))>2
assert a[0x26604:0x26624]==b[0x26604:0x26624] and a[0x29794:0x29a80]==b[0x29794:0x29a80] and a[0x29a98]==b[0x29a98]
