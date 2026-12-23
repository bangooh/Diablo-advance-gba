"""Build v0.87 trial variants. Requires ziglang 0.15.2 and ARM binutils."""
from pathlib import Path
import os, subprocess, sys, hashlib
R=Path(__file__).resolve().parent
os.chdir(R)
B=R/'build';B.mkdir(exist_ok=True)
banks=['monster','ranged','floor_rotation','floor_light','fireflight','magic','masonry','door_texture','audio']
objcopy=os.environ.get('ARM_OBJCOPY','arm-none-eabi-objcopy')
nm=os.environ.get('ARM_NM','arm-none-eabi-nm')
for stem,name in [('masonry','masonry-textures.bin'),('door_texture','door-textures.bin')]:
 data=(R/name).read_bytes();assert len(data)%2560==0
 half=bytes(data[base+y*32+x] for base in range(0,len(data),2560) for y in range(0,80,2) for x in range(0,32,2))
 (B/(stem+'-half.bin')).write_bytes(half)
 symbol='masonryTextures' if stem=='masonry' else 'doorTextureBank'
 (B/(stem+'-half.s')).write_text('.section .rodata\n.balign 4\n.global '+symbol+'\n'+symbol+':\n.incbin "build/'+stem+'-half.bin"\n')
for label,cut,half in [('baseline',0,0),('cutaway',1,0),('cutaway-half',1,1)]:
 asm=[('build/'+s+'-half.s') if half and s in ('masonry','door_texture') else s+'_bank.s' for s in banks]
 elf=B/(label+'.elf');rom=R/('Diablo-Quarter-v0.87-'+label+'.gba')
 subprocess.run([sys.executable,'-m','ziglang','cc','-target','arm-freestanding-eabi','-mcpu=arm7tdmi','-marm','-O2','-fno-builtin','-nostdlib','-Wl,-T,link.ld',f'-DHERO_WALL_CUTAWAY={cut}',f'-DWALL_TEXTURE_HALF={half}','start.s','main.c',*asm,'-o',str(elf)],check=True)
 subprocess.run([objcopy,'-O','binary',str(elf),str(rom)],check=True)
 subprocess.run([sys.executable,'fix.py',str(rom),'--pad-rom'],check=True)
 symbols=subprocess.check_output([nm,'-n',str(elf)],text=True)
 (B/(label+'-symbols.txt')).write_text(symbols)
 data=rom.read_bytes();assert len(data)==32*1024*1024
 for symbol,stem,full in [('masonryTextures','masonry','masonry-textures.bin'),('doorTextureBank','door_texture','door-textures.bin')]:
  off=next(int(l.split()[0],16) for l in symbols.splitlines() if l.split()[-1]==symbol)-0x08000000
  bank=(B/(stem+'-half.bin') if half else R/full).read_bytes()
  assert data[off:off+len(bank)]==bank
 print(label,hashlib.sha256(data).hexdigest())
