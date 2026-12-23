from story import *
sav='end.sav'
Path(sav).unlink(missing_ok=True)
b=run('winstart',state('victory'),' 25 16:8 20 16:40 40 12:1 180 150 +s',save=sav)
print(b[0x25f70],b[0x26604:0x26624].hex(),Path(sav).stat().st_size,len(set(Path(sav).read_bytes())))
b=run('resume',None,Path('r32/regression/load').read_text()+' 14:1 430 +s',save=sav)
print(b[0x25f70],b[0x26604:0x26624].hex(),b[0x29a98])
scene(['winstart/3','winstart/5','winstart','resume'])
