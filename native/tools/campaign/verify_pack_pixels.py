"""Compare two linked ROMs at the decoded monster frame level."""
import ctypes,hashlib,re,struct,sys,zlib
from pathlib import Path

def decode(label):
    rom=Path(f'Diablo-Quarter-v0.93-{label}.gba').read_bytes()
    sym={k:int(a,16)-0x8000000 for a,k in re.findall(r'^(\w+) \w (\w+)$',Path(f'build/{label}-symbols.txt').read_text(),re.M)}
    h=Path('build/combat_monsters.h').read_text()
    n=len(h.split('campaignFrameBytes[]={')[1].split('};')[0].split(','))
    kinds=len(h.split('monsterTypes[]={')[1].split('};')[0].splitlines())
    lib=ctypes.CDLL('build/combat-rows.so')
    def pixels(o,b,w,t):
        p=sym['monsterPixels']+o
        src=rom[p:p+(b&32767)]
        if b&32768:
            l=((w*t+1)&~1)+2*t
            dst=ctypes.create_string_buffer(l)
            fn=lib.campaignDecodeRows if src[0]==32 else lib.campaignFastDecode
            assert fn(dst,l,src,len(src))==0
            # Rendering reads the stored bounds without checking texels.
            # A correct pixel hash alone cannot detect truncated LZ bounds.
            buf=dst.raw
            bounds=buf[-2*t:]
            for y in range(t):
                lo,hi=bounds[y*2:y*2+2]
                assert lo<=hi<=w,(label,o,y,lo,hi,w)
                row=buf[y*w:(y+1)*w]
                assert not row[:lo].strip(b'\xff') and not row[hi:].strip(b'\xff'),(label,o,y)
            return buf[:w*t]
        raw=zlib.decompress(src,-15)
        assert len(raw)==w*t
        return raw
    yield rom[sym['campaignMonsterLut']:sym['campaignMonsterLut']+kinds*256]
    for i in range(n):
        offset,w,t,*anchors=struct.unpack_from('<IHHhhhh',rom,sym['monsterFrames']+16*i)
        b=struct.unpack_from('<H',rom,sym['campaignFrameBytes']+2*i)[0]
        if b:raw=pixels(offset,b,w,t)
        else:
            parts=[]
            for j in range((t+31)//32):
                o,m,rows=struct.unpack_from('<IHH',rom,sym['monsterPixels']+offset+8*j)
                parts.append(pixels(o,m,w,rows))
            raw=b''.join(parts)
        assert len(raw)==w*t
        yield struct.pack('<HHhhhh',w,t,*anchors)+raw

if __name__=='__main__':
    digest=hashlib.sha256()
    for i,(a,b) in enumerate(zip(decode(sys.argv[1]),decode(sys.argv[2]))):
        assert a==b,i-1
        digest.update(a)
    print('PASS palettes and',i,'frames, dimensions and anchors',digest.hexdigest())
