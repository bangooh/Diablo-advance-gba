"""Build the Cathedral release or a separate cycle-profile ROM."""
from pathlib import Path
import argparse,hashlib,os,shutil,subprocess,sys
ROOT=Path(__file__).resolve().parent
ap=argparse.ArgumentParser();ap.add_argument('--mpq');ap.add_argument('--profile',action='store_true');args=ap.parse_args()
if args.mpq:
    subprocess.run([sys.executable,'build_idle_feet.py','--restore'],cwd=ROOT,check=True)
    for script in ['build_player_opacity.py','build_monsters.py','build_life_flask.py','build_ranged_assets.py','build_magic_assets.py','build_audio.py']:
        subprocess.run([sys.executable,script,args.mpq],cwd=ROOT,check=True)
subprocess.run([sys.executable,'build_idle_feet.py'],cwd=ROOT,check=True)
if args.mpq:
    subprocess.run([sys.executable,'source_sprite_audit.py',args.mpq],cwd=ROOT,check=True)
    subprocess.run([sys.executable,'build_bow_strings.py',args.mpq],cwd=ROOT,check=True)
subprocess.run([sys.executable,'clean_sprite_fringe.py'],cwd=ROOT,check=True)
subprocess.run([sys.executable,'tools/campaign/preserve_magic_actor_art.py'],cwd=ROOT,check=True)
subprocess.run([sys.executable,'build_floor_rotations.py'],cwd=ROOT,check=True)
subprocess.run([sys.executable,'build_generated_dungeon.py'],cwd=ROOT,check=True)
subprocess.run([sys.executable,'build_lamp_flames.py'],cwd=ROOT,check=True)
subprocess.run([sys.executable,'build_masonry.py'],cwd=ROOT,check=True)
subprocess.run([sys.executable,'build_doorframe.py'],cwd=ROOT,check=True)
subprocess.run([sys.executable,'build_floor_light.py'],cwd=ROOT,check=True)
subprocess.run([sys.executable,'build_fireflight.py'],cwd=ROOT,check=True)
subprocess.run([sys.executable,'build_contacts.py'],cwd=ROOT,check=True)
subprocess.run([sys.executable,'build_sprite_bounds.py'],cwd=ROOT,check=True)
subprocess.run([sys.executable,'build_additive_palette.py'],cwd=ROOT,check=True)
assert (ROOT/'monster-pixels.bin').exists(),'Run --mpq /path/to/spawn.mpq to create monster assets'
# Zig's assembler cache does not track .incbin contents on this host. Put their
# hash in the assembly source and verify the linked ROM bytes after every build.
pixels=(ROOT/'monster-pixels.bin').read_bytes()
digest=hashlib.sha256(pixels).hexdigest()
(ROOT/'monster_bank.s').write_text('@ Pixel SHA256: '+digest+'\n.section .rodata\n.balign 4\n.global monsterPixels\nmonsterPixels:\n.incbin "monster-pixels.bin"\n')
new_pixels=(ROOT/'ranged-pixels.bin').read_bytes()
(ROOT/'ranged_bank.s').write_text('@ Pixel SHA256: '+hashlib.sha256(new_pixels).hexdigest()+'\n.section .rodata\n.balign 4\n.global rangedPixels\nrangedPixels:\n.incbin "ranged-pixels.bin"\n')
# Stamp every external terrain bank so Zig cannot reuse stale .incbin objects.
for asm,name in [('door_texture_bank.s','door-textures.bin'),('audio_bank.s','audio-pcm.bin')]:
    p=ROOT/asm;body=p.read_text();body='\n'.join(line for line in body.splitlines() if not line.startswith('@ Pixel SHA256:'))+'\n'
    p.write_text('@ Pixel SHA256: '+hashlib.sha256((ROOT/name).read_bytes()).hexdigest()+'\n'+body)
objcopy=os.environ.get('ARM_OBJCOPY') or shutil.which('arm-none-eabi-objcopy') or '/Applications/ArmGNUToolchain/15.3.rel1/arm-none-eabi/bin/arm-none-eabi-objcopy'
env=os.environ.copy();env.setdefault('ZIG_GLOBAL_CACHE_DIR',str(ROOT/'build/zig-global'));env.setdefault('ZIG_LOCAL_CACHE_DIR',str(ROOT/'build/zig-local'))
elf='profile.elf' if args.profile else 'demo.elf'
command=[sys.executable,'-m','ziglang','cc','-target','arm-freestanding-eabi','-mcpu=arm7tdmi','-marm','-O2','-fno-builtin','-nostdlib','-Wl,-T,link.ld']
if args.profile:command.append('-DPROFILE_TIMERS')
command+=['start.s','main.c','monster_bank.s','ranged_bank.s','floor_rotation_bank.s','floor_light_bank.s','fireflight_bank.s','magic_bank.s','masonry_bank.s','door_texture_bank.s','audio_bank.s','-o',elf]
(ROOT/'build').mkdir(exist_ok=True)
subprocess.run(command,cwd=ROOT,check=True,env=env)
rom='profile.gba' if args.profile else 'Diablo-Quarter-v0.86.gba'
subprocess.run([objcopy,'-O','binary',elf,rom],cwd=ROOT,check=True)
header_args=[sys.executable,'fix.py',rom]
if not args.profile:header_args.append('--pad-rom')
subprocess.run(header_args,cwd=ROOT,check=True)
rom_size=(ROOT/rom).stat().st_size
assert rom_size<=32*1024*1024 if args.profile else rom_size==32*1024*1024
nm=os.environ.get('ARM_NM') or str(Path(objcopy).with_name('arm-none-eabi-nm'))
symbols=subprocess.check_output([nm,'-n',elf],cwd=ROOT,text=True)
address=next(int(line.split()[0],16) for line in symbols.splitlines() if line.split()[-1]=='monsterPixels')
data=(ROOT/rom).read_bytes();offset=address-0x08000000
assert data[offset:offset+len(pixels)]==pixels,'Linked monster bank does not match generated assets'
new_address=next(int(line.split()[0],16) for line in symbols.splitlines() if line.split()[-1]=='rangedPixels')-0x08000000
assert data[new_address:new_address+len(new_pixels)]==new_pixels,'Linked ranged bank does not match generated assets'
floor_address=next(int(line.split()[0],16) for line in symbols.splitlines() if line.split()[-1]=='floorRotations')-0x08000000
floor_pixels=(ROOT/'floor-rotations.bin').read_bytes()
assert data[floor_address:floor_address+len(floor_pixels)]==floor_pixels
print('Verified linked monster bank SHA256',digest)
print(rom,(ROOT/rom).stat().st_size)

for symbol,name in [('magicPixels','magic-pixels.bin'),('fireFlightPixels','fireflight-pixels.bin'),('masonryTextures','masonry-textures.bin'),('doorTextureBank','door-textures.bin'),('floorPackedLight','floor-light.bin'),('audioPcm','audio-pcm.bin')]:
 address=next(int(line.split()[0],16) for line in symbols.splitlines() if line.split()[-1]==symbol)-0x08000000
 bank=(ROOT/name).read_bytes();assert data[address:address+len(bank)]==bank,name
print('Verified linked terrain and light banks')
