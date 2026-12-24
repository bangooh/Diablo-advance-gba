"""Offline upgrade of the private R81 build with the owner's MPQ."""
import tempfile,argparse,subprocess,hashlib,struct
from pathlib import Path
from bank import repack,CODE,SPACE
SRC=Path(__file__).resolve().parent
R81='af5977bbca402ce23aa03f8aa94cdc2d551b094705d45192715fa3e45550bfe3'
def compile_hooks(tmp):
    def arm(tool,*args):
        return subprocess.check_output(['arm-none-eabi-'+tool,*args],cwd=tmp)
    arm('gcc','-mcpu=arm7tdmi','-marm','-Os','-ffreestanding','-nostdlib',f'-Wl,-Ttext={hex(0x8000000+CODE)},-e,player','-o','hooks.elf',SRC/'actors.c',SRC/'player.s','-lgcc')
    arm('objcopy','-O','binary','-j','.text','hooks.elf','hooks.bin')
    sym={v[2]:int(v[0],16) for v in map(str.split,arm('nm','hooks.elf').decode().splitlines()) if len(v)==3}
    code=(tmp/'hooks.bin').read_bytes()
    if len(code)>SPACE: raise ValueError("Oversized hooks")
    return code,sym

def install(r,tmp):
    code,sym=compile_hooks(tmp)
    assert not any(r[CODE:CODE+SPACE])
    r[CODE:CODE+len(code)]=code
    def patch(off,old,new):
        assert struct.unpack_from('<I',r,off)[0]==old
        struct.pack_into('<I',r,off,new)
    for off,orig,name in [(0x39fa4,0xe59fc254,'kingLight'),(0x5206c,0xe59f1534,'player'),(0x3a1f0,0xe12fff1e,'warm')]:
        delta=sym[name]-0x8000000-off-8
        assert 0<delta<0x2000000 and not delta%4
        patch(off,orig,0xea000000|(delta//4))
    patch(0x1aac134,0x86fd2c8,sym['town'])
    patch(0x45c900,0xb091b5f0,0x46c04778)
    struct.pack_into('<II',r,0x45c904,0xe51ff004,sym['battle'])
    assert r[0x45ef08:0x45ef0a]==b'81'
    r[0x45ef08:0x45ef0a]=b'82'
    assert len(r)==33554432
    print('R82',hashlib.sha256(r).hexdigest())
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for key in ('base','mpq','out'):p.add_argument(key,type=Path)
    args=p.parse_args()
    r=bytearray(args.base.read_bytes())
    if hashlib.sha256(r).hexdigest()!=R81:raise SystemExit('Requires the unmodified R81 release')
    with tempfile.TemporaryDirectory() as temp:
        repack(r,args.mpq,Path(temp))
        install(r,Path(temp))
    with args.out.open('xb') as f:f.write(r)
