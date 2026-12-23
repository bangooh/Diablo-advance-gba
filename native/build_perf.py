from pathlib import Path
import argparse,os,subprocess,sys,re,hashlib
p=argparse.ArgumentParser();p.add_argument('label');p.add_argument('--profile',action='store_true');p.add_argument('--no-reciprocal-table',action='store_true');p.add_argument('--scale',type=int,choices=[1,2],default=1);p.add_argument('--yscale',type=int,choices=[1,2],default=1);p.add_argument('--hw-floor',action='store_true');p.add_argument('--campaign-native',action='store_true');args=p.parse_args()
R=Path(__file__).resolve().parent;os.chdir(R);Path('build').mkdir(exist_ok=True)
if args.scale==2 and args.yscale==2 and not Path('fast-floor-rotations.bin').exists():
 subprocess.run([sys.executable,'build_fast_floor.py'],check=True)
# The assembly door-frame skip is valid only for this guaranteed-empty region.
# Refuse a changed asset rather than silently clipping opaque door pixels.
if '-DDOOR_EMPTY_SKIP=0' not in os.environ.get('EXTRA_CFLAGS','').split():
    door_pixels=Path('door-textures.bin').read_bytes()
    assert all(door_pixels[shade*2560+y*32+x]==255
               for shade in range(16) for y in range(35,80) for x in range(8,24)), 'Door empty-span mask no longer matches source art'
    # Union across all light levels. Every discarded texel must be a colour key.
    assert len(door_pixels)==2*16*80*32
    bounds=[]
    for bank in range(2):
        row=[]
        for x in range(32):
            ys=[y for y in range(80) if any(door_pixels[(bank*16+l)*2560+y*32+x]!=255 for l in range(16))]
            row.append(min(ys,default=80) if bank else max(ys,default=-1)+1)
        bounds.append('{'+','.join(map(str,row))+'}')
    Path('build/door-column-bounds.h').write_text('static const u8 doorColumnBounds[2][32]={'+','.join(bounds)+'};\n')
if args.hw_floor and args.campaign_native:
 from tools.campaign.build_magic_direct import build as build_magic_direct
 from tools.campaign.build_combat_rows import build as build_combat_rows
 from tools.campaign.build_wall_columns import build as pack_columns,verify as verify_columns
 flags=os.environ.get('EXTRA_CFLAGS','').split()
 packed_columns=('-DCPU_WALL_COLUMNS=1' in flags and '-DHW_WALL_STRIPS=1' not in flags
                 and not any(f.startswith('-DCAMPAIGN_CODEC_TEST') for f in flags))
 # Spend only the space needed for the remaining knight/caster poses.
 build_combat_rows(R,budget=802000 if packed_columns else 221000)
 from tools.campaign.pose_codec import repack
 repack(R)
 from tools.campaign.pack_hot_effects import pack as pack_hot_effects
 pack_hot_effects(R)
 build_magic_direct(R)
 from tools.campaign.build_unique_monsters import build as build_uniques
 build_uniques(R)
 if packed_columns:pack_columns(R)
 from tools.campaign.build_town_collision import build as build_town_collision
 from tools.campaign.build_town_floor_shading import build as build_town_floor_shading
 build_town_collision()
 build_town_floor_shading(R)
from tools.campaign.build_panel_spans import build as build_panel_spans
build_panel_spans(R)
banks=['monster','ranged','floor_rotation','floor_light','fireflight','magic','masonry','door_texture','audio']
# Affine hardware floor never samples the software rotation bank.
if args.hw_floor and args.scale==1:banks.remove('floor_rotation')
if args.hw_floor and args.campaign_native:banks.append('armor')
elf='build/'+args.label+'.elf';rom='Diablo-Quarter-v0.93-'+args.label+'.gba'
def stamped_bank(path):
    source=Path(path).read_text();names=re.findall(r'\.incbin\s+"([^"]+)"',source)
    digest=hashlib.sha256(source.encode()+b''.join(Path(n).read_bytes() for n in names)).hexdigest()
    out=Path('build')/(Path(path).stem+'-'+digest[:20]+'.s')
    out.write_text('/* Asset content SHA256: '+digest+' */\n'+source)
    return str(out)
def bank_asm(bank):
    if bank=='armor':return 'campaign/armor_bank.s'
    if args.hw_floor and args.campaign_native and bank=='monster':return 'build/combat_bank.s'
    if args.campaign_native and bank=='magic':return 'build/hot_magic_bank.s'
    if args.campaign_native and bank in ('monster','ranged','magic'):return 'campaign/'+bank+'_bank.s'
    if bank=='floor_rotation' and args.scale==2 and args.yscale==2:return 'fast_floor_bank.s'
    if args.hw_floor and bank in ('masonry','door_texture'):
        # Colour 0 is transparent over the hardware floor; 167 is also black.
        asm=Path(bank+'_bank.s').read_text();name=re.search(r'\.incbin\s+"([^"]+)"',asm)[1]
        out=Path('build/hw-'+name);out.write_bytes(bytes(167 if v==0 else v for v in Path(name).read_bytes()))
        if args.campaign_native and bank=='masonry':
            # Keep all 16 shades contiguous for wallBlockTex. Only identical
            # complete material sets can share a pointer in this table.
            raw=out.read_bytes()
            stride=16*2560
            assert len(raw)==20*stride
            materials=[raw[i:i+stride] for i in range(0,len(raw),stride)]
            unique=list(dict.fromkeys(materials))
            indices=[unique.index(m) for m in materials]
            assert b''.join(unique[i] for i in indices)==raw
            out=Path('build/hw-masonry-unique.bin')
            out.write_bytes(b''.join(unique))
            asm=asm.replace('masonryTextures','masonryPixels')
            asm+='\n.balign 4\n.global masonryTextures\nmasonryTextures:\n'
            asm+=''.join(f'.word masonryPixels+{i*stride}\n' for i in indices)
        path=Path('build/hw_'+bank+'_bank.s');path.write_text(asm.replace('"'+name+'"','"'+str(out)+'"'));return str(path)
    return bank+'_bank.s'
cmd=[sys.executable,'-m','ziglang','cc','-target','arm-freestanding-eabi','-mcpu=arm7tdmi','-marm','-O2','-fomit-frame-pointer','-fno-builtin','-nostdlib','-Wl,-T,link.ld',f'-DTERRAIN_XSTEP={args.scale}',f'-DTERRAIN_YSTEP={args.yscale}']
if args.profile:cmd+=['-DPROFILE_TIMERS']
if args.hw_floor:cmd+=['-DHW_FLOOR=1']
campaign_objects=[]
if args.campaign_native:
    assert args.hw_floor, 'Native campaign requires hardware floor'
    cmd+=['-DCAMPAIGN_NATIVE=1','-DPACKED_MASONRY=1','-DCOMBAT_ROWS=1']
    if packed_columns:cmd+=['-DSHARED_WALL_COLUMNS=1']
    campaign_objects+=[stamped_bank('build/region-columns.s' if packed_columns else 'campaign/region_bank.s'),stamped_bank('campaign/town_bank.s'),'campaign/stack.s']
    sources=[f'reference/campaign16/src/worldgen/{n}.c' for n in ('runtime','l2','l3','l4')]+['campaign/native_map.c','campaign/libc.c','campaign/vendor/tinf/tinflate.c','campaign/fast_decode_arm.s','campaign/direct_rows.c','campaign/port_items/core.c','campaign/port_items/shop.c']
    for i,src in enumerate(sources):
        obj=f'build/campaign-{i}.o'
        subprocess.run([sys.executable,'-m','ziglang','cc','-target','arm-freestanding-eabi','-mcpu=arm7tdmi',('-marm' if src.endswith('fast_decode_arm.s') else '-mthumb'),('-O2' if src.endswith(('fast_decode.c','tinflate.c','/l2.c','/l3.c')) else '-Oz'),'-fno-builtin','-DTINF_GBA=1','-c',src,'-o',obj],check=True)
        if not src.endswith('fast_decode_arm.s'):
            subprocess.run([os.environ.get('ARM_OBJCOPY','arm-none-eabi-objcopy'),'--rename-section','.text=.romtext',obj],check=True)
        campaign_objects.append(obj)
from build_wall_reciprocal import build as build_wall_reciprocal
reciprocal_asms=[] if args.no_reciprocal_table else [build_wall_reciprocal(R,64000 if args.campaign_native else 131072)]
if reciprocal_asms:cmd+=['-DWALL_RECIPROCAL_TABLE=1']
cmd+=os.environ.get('EXTRA_CFLAGS','').split()
if args.scale==2 and args.yscale==2:cmd+=['-DFLOOR_FAST_BANK']
asms={b:stamped_bank(bank_asm(b)) for b in banks}
subprocess.run(cmd+['start.s','main.c']+campaign_objects+reciprocal_asms+(['wall_span.s'] if args.scale==1 else [])+(['hw_copy.s','sprite_span.s'] if args.hw_floor else [])+[asms[b] for b in banks]+['-o',elf],check=True)
subprocess.run([os.environ.get('ARM_OBJCOPY','arm-none-eabi-objcopy'),'-O','binary',elf,rom],check=True)
subprocess.run([sys.executable,'fix.py',rom,'--pad-rom'],check=True)
raw=subprocess.check_output([os.environ.get('ARM_NM','arm-none-eabi-nm'),'-n',elf],text=True);Path('build/'+args.label+'-symbols.txt').write_text(raw)
assert Path(rom).stat().st_size==33554432

# Validate the finished ROM against the exact compiled asset banks.
data=Path(rom).read_bytes()
assert ((sum(data[0xa0:0xbd])+data[0xbd]+0x19)&255)==0
symbols={l.split()[2]:int(l.split()[0],16) for l in raw.splitlines() if len(l.split())==3}
for bank in banks:
    asm=Path(asms[bank]).read_text()
    symbol=re.search(r'\.global\s+(\w+)',asm)[1]
    filename=re.search(r'\.incbin\s+"([^"]+)"',asm)[1]
    if symbol not in symbols and 'CAMPAIGN_CODEC_TEST=1' in os.environ.get('EXTRA_CFLAGS',''):continue
    if symbol not in symbols and args.hw_floor and bank=='floor_rotation':continue  # unused: hardware floor
    payload=Path(filename).read_bytes(); offset=symbols[symbol]-0x08000000
    assert data[offset:offset+len(payload)]==payload,bank
    if args.campaign_native and bank=='masonry':
        import struct
        ptrs=struct.unpack_from('<20I',data,symbols['masonryTextures']-0x08000000)
        assert b''.join(data[a-0x08000000:a-0x08000000+40960] for a in ptrs)==Path('build/hw-masonry-textures.bin').read_bytes()
        print('PASS 320 masonry shades reconstructed from linked ROM')
if args.campaign_native:
    payload=Path('campaign/region-walls.bin').read_bytes();offset=symbols['campaignWallPixels']-0x08000000
    if packed_columns:
        packed=Path('build/region-columns.bin').read_bytes()
        assert data[offset:offset+len(packed)]==packed
        verify_columns(payload,data[offset:offset+len(packed)])
    else:assert data[offset:offset+len(payload)]==payload,'campaign region wall bank'
    payload=Path('campaign/town-bank.bin').read_bytes();offset=symbols['townBank']-0x08000000
    assert data[offset:offset+len(payload)]==payload,'town bank'
assert symbols['__iwram_end']<=0x03007800
if args.campaign_native:assert symbols['__iwram_end']<=0x03007300, 'Reserve at least 3 KiB below the system stack for campaign transitions'
assert symbols['__bss_end']<=0x02040000
print('PASS header, size,',len(banks),'asset banks, IWRAM and EWRAM limits')

# The speed table must also match the linked ROM; .incbin is cache-sensitive.
if reciprocal_asms and 'wallReciprocalFast' in symbols:
    reciprocal_payload=Path('build/wall-reciprocal.bin').read_bytes()
    offset=symbols['wallReciprocalFast']-0x08000000
    assert data[offset:offset+len(reciprocal_payload)]==reciprocal_payload
    print('PASS exact reciprocal bank')
