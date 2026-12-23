"""Compare all spell and spitter frames in the linked ROMs, including transparent margins."""
from pathlib import Path
import re,struct,sys,ctypes,zlib

def frames(label):
    bank=Path('Diablo-Quarter-v0.93-'+label+'.gba').read_bytes()
    sym={k:int(a,16)-0x8000000 for a,k in re.findall(r'^(\w+) \w (\w+)$',Path('build/'+label+'-symbols.txt').read_text(),re.M)}
    def at(k,i,fmt):
        return struct.unpack_from(fmt,bank,sym[k]+i*struct.calcsize(fmt))
    decoder=ctypes.CDLL('build/combat-rows.so').campaignFastDecode
    decoder.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint]
    count=len(Path('campaign/magic_codec.h').read_text().split('campaignMagicSizes[]={')[1].split('}')[0].split(','))
    for i in range(count):
        first,w,h,x,y=at('magicFrames',i,'<IBBhhxx')
        pos=sym['magicPixels']+at('campaignMagicOffsets',i,'<I')[0]
        b=at('campaignMagicSizes',i,'<H')[0]
        if b&32768:
            buf=ctypes.create_string_buffer(w*h)
            n=b&32767
            assert decoder(buf,w*h,bank[pos:pos+n],n)==0
            pixels=buf.raw
        elif b:pixels=zlib.decompress(bank[pos:pos+b],-15)
        else:
            pixels=bytearray([255])*(w*h)
            for j in range(h):
                lo,hi=at('campaignMagicBounds',first+j,'<BB')
                offset=pos+struct.unpack_from('<H',bank,pos+2*j)[0]
                assert lo<=hi<=w
                pixels[j*w+lo:j*w+hi]=bank[offset:offset+hi-lo]
        assert len(pixels)==w*h
        yield w,h,x,y,pixels
    count=Path('campaign/spitter_art.h').read_text().split('spitFrames[]={')[1].split('};')[0].count('{')
    for i in range(count):
        off,n,w,h,x,y=at('spitFrames',i,'<HHBBbb')
        pos=sym['spitPixels']+off
        pixels=zlib.decompress(bank[pos:pos+n],-15) if n else bank[pos:pos+w*h]
        assert len(pixels)==w*h
        yield w,h,x,y,pixels

if __name__=='__main__':
    for j,(a,b) in enumerate(zip(frames(sys.argv[1]),frames(sys.argv[2]))):
        assert a==b,j
    print('PASS',j+1,'spell and spit frames')
