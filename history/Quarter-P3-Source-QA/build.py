import sys,hashlib,subprocess
from pathlib import Path
b=bytearray(Path(sys.argv[1]).read_bytes())
if hashlib.sha256(b).hexdigest()!='37b22b6dba2b66794a981e390a525bdfeaef2b04f695d82ef70a1665984a4408':raise ValueError("Expected P2")
subprocess.run("arm-none-eabi-as -mcpu=arm7tdmi fast.s -o fast.o && arm-none-eabi-ld -Ttext 0 -e 0 fast.o -o fast.elf && arm-none-eabi-objcopy -O binary fast.elf fast.bin",shell=True,check=True)
c=Path("fast.bin").read_bytes()
a=0x1a2d540
if len(c)>0x1a2e000 or any(b[a:len(c)]):raise ValueError("Overlap")
b[0x1a63c:0x1a640]=c[0x1a63c:0x1a640]
b[a:len(c)]=c[a:]
print(len(c)-a,hashlib.sha256(b).hexdigest())
Path('Diablo-Quarter-v0.8.1-P3.gba').write_bytes(b)
