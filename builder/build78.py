from pathlib import Path
import hashlib,struct,subprocess,tempfile,sys
ROOT=Path(__file__).resolve().parent
BASE='f134e885194f81446013434799a67818d73b91d51a717821e40401306725e970'
START=0x1a3d600
def patch(b):
    if hashlib.sha256(b).hexdigest()!=BASE:
        raise ValueError('Expected unmodified QR77.gba')
    with tempfile.TemporaryDirectory() as t:
        def arm(tool,*args):
            return subprocess.check_output(['arm-none-eabi-'+tool,*args],cwd=t)
        arm('as','-mcpu=arm7tdmi',str(ROOT/'magic.s'),'-o','target.o')
        arm('ld','-Ttext',hex(0x8000000+START),'-e','sector','target.o','-o','target.elf')
        sym={v[2]:int(v[0],16) for v in map(str.split,arm('nm','target.elf').decode().splitlines()) if len(v)==3}
        arm('objcopy','-O','binary','-j','.text','target.elf','target.bin')
        block=(Path(t)/'target.bin').read_bytes()
    if len(block)>256 or any(b[START:START+len(block)]):
        raise ValueError('No space for selector')
    b[START:START+len(block)]=block
    def word(offset,v):
        struct.pack_into('<I',b,offset,v)
    for addr,label in [(0x3b814,'init'),(0x3b874,'limit'),(0x3b8b4,'sector'),(0x3b8ec,'checked')]:
        delta=sym[label]-(0x8000000+addr+8)
        if delta%4 or not -(1<<25)<=delta<(1<<25):
            raise ValueError('Branch out of range')
        word(addr,0xea000000|((delta//4)&0xffffff))
    b[0x45ef08:0x45ef0a]=b'78'
    return b
if __name__=='__main__':
    image=patch(bytearray(Path(sys.argv[1]).read_bytes()))
    with Path(sys.argv[2]).open('xb') as f:f.write(image)
    print(hashlib.sha256(image).hexdigest())
