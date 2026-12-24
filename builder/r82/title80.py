"""Apply title layout D after building the unmodified shoulder-view R78 image."""
import sys,struct,hashlib
from pathlib import Path
GLYPHS = ['...H....HHHH...H.....H....H....H....H...HHH...HHHH', '..H.H....G..H..S.....S...H.H...GH...G..H...H..G...', '..S.S....G...H..H...H....S.S...GSH..G.H.......G...', '.H...H...G...G..S...S...H...H..G.SH.G.G......HGHHH', '.SHHHS...G...S...H.H....SHHHS..G..SHG.S.......G...', 'H.....H..G..H....S.S...H.....H.G...SG..H...H..G...', 'S.....S.HSHH......H....S.....S.S....S...HHH...SHHH']
def title_section():
    colors = {'H':2,'S':42,'G':10}
    ink = {(158+x,125+y):colors[c] for y,row in enumerate(GLYPHS)
           for x,c in enumerate(row) if c!='.'}
    pixels = {(x+i,y+j):251 for x,y in ink for i in (-1,0,1) for j in (-1,0,1)}
    pixels.update(ink)
    base = 0x1a3d700  # after the R78 spell selector allocation
    hook = 0x6c2c4    # PRESS START path
    def jump(a,b):
        if (b-a)%4 or not -(1<<25)<=b-a-8<(1<<25):
            raise ValueError('Invalid branch')
        return 0xea000000 | (((b-a-8)//4)&0xffffff)
    # ARM7TDMI. Load framebuffer from [r9], then write (offset<<8)|index
    # entries up to a zero terminator. Restore the displaced string load.
    code=[0xe5990000,0xe28f101c,0xe4912004,0xe3520000,0x11a03422,
          0x17c02003,0x1afffffa,0xe59f2000,jump(base+32,hook+4),0x0807746d]
    code.extend(((y*240+x)<<8)|col for (x,y),col in sorted(pixels.items()))
    code.append(0)
    block=struct.pack('<%dI'%len(code),*code)
    return base,block,hook,jump(hook,base)

def patch(rom):
    if hashlib.sha256(rom).hexdigest()!='07fbc5dc5b4282ec693f0db71909eb6521dd61c90cabf5fec802224cb282ff6a':
        raise ValueError('Expected original QR78.gba')
    base,block,hook,branch=title_section()
    if len(block)>0x700 or any(rom[base:base+len(block)]):
        raise ValueError('Title slot unavailable')
    rom[base:base+len(block)]=block
    struct.pack_into('<I',rom,hook,branch)
    rom[0x45ef08:0x45ef0a]=b'80'
    return rom
if __name__=='__main__':
    output=patch(bytearray(Path(sys.argv[1]).read_bytes()))
    with Path(sys.argv[2]).open('xb') as f:
        f.write(output)
    print(hashlib.sha256(output).hexdigest())
