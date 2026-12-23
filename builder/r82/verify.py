"""Check every non-King frame, including all strips and previously direct ROM data."""
from bank import *
import tempfile,statistics,hashlib
def parts(r,i):
    o,w,h=struct.unpack_from('<IHH',r,META+i*16)
    n=struct.unpack_from('<H',r,LENS+2*i)[0]
    for y in range(1 if n else (h+31)//32):
        a,b,rows=(o,n,h) if n else struct.unpack_from('<IHH',r,BASE+o+8*y)
        yield b,w,rows,r[BASE+a:BASE+a+(b&32767)]
def verify(old,new,tmp):
    check=codec(tmp)
    changed=0
    assert len(old)==len(new)==33554432
    assert old[0x148a730:0x1aac134]==new[0x148a730:0x1aac134]
    assert old[0x1aac138:]==new[0x1aac138:]
    assert old[0x7ff0:0x7ff4]==new[0x7ff0:0x7ff4]
    for i in range(17192):
        if FIRST<=i<END:continue
        at=META+i*16+4
        assert old[at:at+12]==new[at:at+12],i
        before=list(parts(old,i));after=list(parts(new,i))
        assert len(before)==len(after)
        for a,b in zip(before,after):
            if a==b:continue
            n,w,h,src=a;m,x,y,dst=b
            assert (w,h)==(x,y) and n&32768 and m&32768 and src[0] in (16,17) and dst[0]==33,i
            size=((w*h+1)&~1)+2*h
            assert check(src,size)==check(dst,size),i
            changed+=1
    for i in range(FIRST,END):
        (n,w,h,src),=parts(new,i)
        assert src[0]==33 and n&32768
        decoded=check(src,((w*h+1)&~1)+2*h)
        assert max(decoded[:w*h].replace(b'\xff',b''))<39
    for i in range(216):
        at,n,w,h=struct.unpack_from('<IHBB',new,CODE+SPACE+i*12)
        assert n&32768
        check(new[at:at+(n&32767)],((w*h+1)&~1)+2*h)
    for start,count in [(4648,96),(10224,64)]:
        print(start,[statistics.median(struct.unpack_from('<H',r,META+16*i+6)[0] for i in range(start,start+count)) for r in (old,new)])
    print('Verified all 17192 monster frames and 216 hit poses.',changed,'equivalent re-encodings')
    print(hashlib.sha256(new).hexdigest())
if __name__=='__main__':
    with tempfile.TemporaryDirectory() as tmp:verify(Path(sys.argv[1]).read_bytes(),Path(sys.argv[2]).read_bytes(),Path(tmp))
