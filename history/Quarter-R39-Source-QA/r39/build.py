from pathlib import Path
import struct,hashlib,os,sys,subprocess
rom=bytearray(Path('r38/r38.gba').read_bytes())
assert hashlib.sha256(rom).hexdigest()=='f3e0bc3e0523aa69ea012cadf95a10b82e87fd171fff81e771a1651d9811bf3f'
os.environ.update(ZIG_GLOBAL_CACHE_DIR='/tmp/quarter-zig-cache',ZIG_LOCAL_CACHE_DIR='/tmp/quarter-zig-local')
def zig(args):subprocess.check_call([sys.executable,'-m','ziglang']+args.split())
zig('cc -target arm-freestanding-eabi -mcpu=arm7tdmi -marm -Oz -fno-builtin -nostdlib -Wl,-T,r39/link.ld r39/gate.s r39/wall.c -o r39/wall.elf')
zig('objcopy -O binary r39/wall.elf r39/wall.bin')
start=0x71b494
code=Path('r39/wall.bin').read_bytes()
assert 0<len(code)<=708
rom[start:start+len(code)]=code
Path('r39/Quarter-R39-Walls.gba').write_bytes(rom)
print(len(code),hashlib.sha256(rom).hexdigest())
