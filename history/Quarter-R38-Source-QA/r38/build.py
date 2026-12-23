from pathlib import Path
import struct,hashlib,os,sys,subprocess
rom=bytearray(Path('r37/r37.gba').read_bytes())
assert hashlib.sha256(rom).hexdigest()=='492cc9f04a922fd514d4967604ec0edbb62d0d4b05f6b5054fca95b3d23a8fd7'
cells=Path('r38/cells').read_bytes()
assert len(cells)==6400
ids=rom[0x9fcf6:0x9fcf6+6400]
mask=bytearray(800)
# Draw a boundary mask on solid source cells only. Cathedral has no building ID.
faces=[struct.unpack_from('<9h',rom,0x131a46+18*i) for i in range(179) if rom[0x131992+i]==10]
def cathedral(x,z):
 if not (10<=x<=24 and 55<=z<=74) or (16<=x<=18 and z<=59):return False
 for mat,ax,az,bx,bz,*_ in faces:
  if mat&256:continue
  dx=bx-ax;dz=bz-az
  t=min(1,max(0,((256*x+128-ax)*dx+(256*z+128-az)*dz)/max(1,dx*dx+dz*dz)))
  if (256*x+128-ax-dx*t)**2+(256*z+128-az-dz*t)**2<310**2:return True
 return False
for i in range(6400):
 if not cells[i] and (ids[i] or cathedral(i%80,i//80)):mask[i>>3]|=1<<(i&7)
Path('r38/mask.bin').write_bytes(mask)
os.environ.update(ZIG_GLOBAL_CACHE_DIR='/tmp/quarter-zig-cache',ZIG_LOCAL_CACHE_DIR='/tmp/quarter-zig-local')
def zig(args):subprocess.check_call([sys.executable,'-m','ziglang']+args.split())
zig('cc -target arm-freestanding-eabi -mcpu=arm7tdmi -marm -Oz -fno-builtin -nostdlib -Wl,-T,r38/link.ld r38/gate.s r38/wall.c -o r38/wall.elf')
zig('objcopy -O binary r38/wall.elf r38/wall.bin')
start=0x71b494
code=Path('r38/wall.bin').read_bytes()
print(len(code),'bytes',sum(bin(b).count('1') for b in mask),'cells')
assert len(code)<=708 and rom[0x4c230:0x4c234].hex()=='da7d49e2'
rom[start:start+len(code)]=code
rom[0x71b758:0x71ba78]=mask
struct.pack_into('<I',rom,0x4c230,0xeb000000|((start-0x4c238)//4))
Path('r38/r38.gba').write_bytes(rom)
print(hashlib.sha256(rom).hexdigest())
