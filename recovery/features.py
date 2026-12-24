"""Build the HUD, movement, multiplayer and frame-rate changes."""
import shutil
import subprocess
import sys
from PIL import Image
from audio_stages import HISTORY, check


def order_veneers(d):
    """Normalize the order of two GNU ld interworking veneers in the lobby."""
    import re
    import struct
    symbols={v[2]:int(v[0],16) for line in (d/'sym').read_text().splitlines()
             if len(v:=line.split())==3}
    arm=symbols['____aeabi_idiv0_from_arm']
    thumb=symbols['__travel_from_thumb']
    if arm < thumb:
        return
    assert arm==thumb+8
    image=d/'lobby.bin'
    code=bytearray(image.read_bytes())
    base=int(subprocess.check_output(['arm-none-eabi-objdump','-h','lobby.elf'],cwd=d,text=True).split(' .text ')[1].split()[1],16)
    pos=thumb-base
    assert struct.unpack_from('<HH',code,pos)==(0x4778,0xe7fd)
    jump=struct.unpack_from('<I',code,pos+4)[0]
    assert jump>>24==0xea
    code[pos:pos+20]=code[pos+8:pos+20]+code[pos:pos+8]
    struct.pack_into('<I',code,pos+16,jump-3)
    dump=subprocess.check_output(['arm-none-eabi-objdump','-d','lobby.elf'],cwd=d,text=True)
    seen=set()
    for line in dump.splitlines():
        match=re.search(r'^\s*([\da-f]+):.*\s(bl|b)\s+([\da-f]+) <([^>]+)>$',line)
        if not match:
            continue
        src=int(match[1],16)-base
        dest=int(match[3],16)
        if dest==thumb and match[2]=='bl':
            hi,lo=struct.unpack_from('<HH',code,src)
            off=((hi&2047)<<11 | (lo&2047))+6
            struct.pack_into('<HH',code,src,0xf000|((off>>11)&2047),0xf800|(off&2047))
            seen.add(dest)
        if dest==arm and match[2]=='b':
            op=struct.unpack_from('<I',code,src)[0]
            struct.pack_into('<I',code,src,op-2)
            seen.add(dest)
    assert seen=={arm,thumb}
    image.write_bytes(code)


def skills(d):
    b=bytearray((d/'QR57Info.gba').read_bytes())
    with Image.open(d/'r58/skills.png') as image:
        assert image.mode=='L' and image.size==(72,24)
        pixels=bytes((38,43,51,57,33)[(v*4+127)//255] for x in (0,24,48)
                     for v in image.crop((x,0,x+24,24)).getdata())
    b[0x6fcb38:0x6fcb38+len(pixels)]=pixels
    b[0x45ef08:0x45ef0a]=b'58'
    (d/'QR58Skills.gba').write_bytes(b)


def build(root, previous):
    root.mkdir()
    for i in [54,55,56,57,58,60,61,62,63,64,65,66,67,'67B',70,71,74,75,76]:
        src,=HISTORY.glob(f'R{i}-*QA')
        if i in (54,55,56):
            src=src/f'pkg{i}'
        d=root/f'r{i}'
        nested=i in (54,55,56,57,58,60,61,63)
        if nested:
            shutil.copytree(src/f'r{i}',d/f'r{i}')
        else:
            shutil.copytree(src,d)
        shutil.copyfile(previous,d/previous.name)
        def run(*args):
            subprocess.run([sys.executable,'-B',*args],cwd=d,check=True)
        if i==58:
            skills(d)
        elif i in (65,66,67,'67B',70,74):
            shell=(d/'build.sh').read_text().replace('python3 patch.py','')
            subprocess.run(['bash','-ec',shell],cwd=d,check=True)
            if i==67: order_veneers(d)
            run('patch.py')
        elif i==62:
            run('build.py',previous.name,'QR62Slot.gba')
        elif i==60:
            run('r60/build.py','QR60Auto.gba')
        elif i==75:
            run('optimize.py')
        elif i==76:
            run('build76.py')
        else:
            run(f'r{i}/build.py' if nested else 'build.py')
        previous,=(p for p in d.glob('*.gba') if p.name!=previous.name)
        print('Finished',previous.name,flush=True)
    return previous
