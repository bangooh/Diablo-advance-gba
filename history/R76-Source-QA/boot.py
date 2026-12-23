from mac import *
out=open('boot.log','w')
for command in '160 12:8 40 14:1 40 14:1 60 16:0 40 14:1 45 14:1 100 160 120:10 120:20 120:40 120:80 20 10:8 60 10:2 60 200:10'.split():
 s=command.split(':');key(int(s[1],16) if len(s)>1 else 0)
 for _ in range(int(s[0])):frame()
 print(command,read(0x2025fb4),read(0x2025fac),read(0x2025f98),read(0x2025f94),file=out,flush=True)
 Path('boot.rgba').write_bytes(pic.raw)
