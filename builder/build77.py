from pathlib import Path
import hashlib,struct,subprocess,tempfile,sys
ROOT=Path(__file__).resolve().parent
BASE='03121093969defc32838e4e09446d47e40c7da4c9d70cec7eb44039ddf10476c'
START=0x1a3d520
def patch(b):
    if hashlib.sha256(b).hexdigest()!=BASE:
        raise ValueError('Expected unmodified QR76.gba')
    with tempfile.TemporaryDirectory() as t:
        def arm(tool,*args):
            return subprocess.check_output(['arm-none-eabi-'+tool,*args],cwd=t)
        arm('as','-mcpu=arm7tdmi',str(ROOT/'priority.s'),'-o','target.o')
        arm('ld','-Ttext',hex(0x8000000+START),'-e','sector','target.o','-o','target.elf')
        sym={v[2]:int(v[0],16) for v in map(str.split,arm('nm','target.elf').decode().splitlines()) if len(v)==3}
        arm('objcopy','-O','binary','-j','.text','target.elf','target.bin')
        block=(Path(t)/'target.bin').read_bytes()
    if len(block)>256 or any(b[START:START+len(block)]):
        raise ValueError('No space for selector')
    b[START:START+len(block)]=block
    def word(offset,v):
        struct.pack_into('<I',b,offset,v)
    word(0x27e2c,0xe3a0b606) # initial score 0x600000
    word(0x27ec0,0xe3570819) # exclusive 5-tile distance limit
    word(0x27e54,0x159db000) # ldrne fp,[sp]
    word(0x67670,sym['sector'])
    word(0x27ed0,((sym['distance']-0x8027ed8)//4&0xffffff)|0x0a000000)
    b[0x45ef08:0x45ef0a]=b'77'
    return b
if __name__=='__main__':
    image=patch(bytearray(Path(sys.argv[1]).read_bytes()))
    with Path(sys.argv[2]).open('xb') as f:f.write(image)
    print(hashlib.sha256(image).hexdigest())
