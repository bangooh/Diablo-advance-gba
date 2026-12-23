import hashlib,struct,subprocess
from pathlib import Path
b=bytearray(next(Path('.').glob('*P1.gba')).read_bytes())
assert hashlib.sha256(b).hexdigest()=='84f2d2f4f81c5d807708df0567e3958d34ea28cb931d94878177e50268248135'
subprocess.run('arm-none-eabi-as -mcpu=arm7tdmi perf/tune.s -o perf/temp.o && arm-none-eabi-ld -Ttext 0 -e 0 perf/temp.o -o perf/temp.elf && arm-none-eabi-objcopy -O binary perf/temp.elf perf/temp.bin',shell=True,check=True)
c=Path('perf/temp.bin').read_bytes()
assert not any(b[0x1a2d400:0x1a2e400])
for l,h in [(0x1a60c,0x1a630),(0x1a7f8,0x1a800),(0x1a88c,0x1a8fc),(0x5de54,0x5df18),(0x1a2d400,len(c))]:b[l:h]=c[l:h]
for j in range(512):struct.pack_into('<H',b,0x1a2e000+j*2,int(f'{j:09b}'[::-1],2))
assert len(b)==33554432
Path('Diablo-Quarter-v0.8.1-P1-R2.gba').write_bytes(b)
