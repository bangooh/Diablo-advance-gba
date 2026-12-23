"""Generate a derived effect bank. Never modify source assets."""
import ctypes
import re
import struct
import zlib


def pack(root):
    out=root/'build'
    h=(root/'campaign/magic_codec.h').read_text()
    bank=(root/'campaign/magic-pixels.bin').read_bytes()
    def array(key):
        return list(map(int,h.split(key+'[]={')[1].split('}')[0].split(',')))
    offsets,sizes,bounds=map(array,('campaignMagicOffsets','campaignMagicSizes','campaignMagicBounds'))
    src=(root/'magic_assets.h').read_text()
    def rows(key):
        return [tuple(map(int,re.findall(r'-?\d+',s))) for s in re.findall(r'\{([^{}]+)\}',src.split(key+'[]={')[1].split('};')[0])]
    clips=rows('magicClips')
    frames=rows('magicFrames')
    hot=set()
    for name in ('ART_INFERNO','ART_LGHNING'):
        a,n,d=clips[int(re.search(r'#define '+name+r' (\d+)',src)[1])]
        hot.update(offsets[a:a+n*d])
    decoder=ctypes.CDLL(str(out/'combat-rows.so')).campaignFastDecode
    decoder.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint]
    payload=bytearray()
    mapping={}
    ends=dict(zip(sorted(set(offsets)),sorted(set(offsets))[1:]+[len(bank)]))
    assert len(offsets)==len(sizes)==len(frames)
    for i,(o,n) in enumerate(zip(offsets,sizes)):
        first,w,t=frames[i][:3]
        if o in mapping:
            if o in hot:assert mapping[o][1:]==(first,w,t)
            continue
        assert not len(payload)%4
        mapping[o]=(len(payload),first,w,t)
        if not n or o not in hot:
            payload.extend(bank[o:ends[o]])
            continue
        data=bank[o:o+(n&32767)]
        if n&32768:
            buf=ctypes.create_string_buffer(w*t)
            assert decoder(buf,w*t,data,len(data))==0
            raw=buf.raw
        else:raw=zlib.decompress(data,-15)
        assert len(raw)==w*t
        packed=bytearray(2*t)
        for y in range(t):
            limit=bounds[first+y]
            lo,hi=limit&255,limit>>8
            assert 0<=lo<=hi<=w
            row=raw[y*w:y*w+w]
            assert row==bytes([255])*lo+row[lo:hi]+bytes([255])*(w-hi)
            struct.pack_into('<H',packed,2*y,len(packed))
            packed.extend(row[lo:hi])
        payload.extend(packed)
        payload.extend(bytes(-len(payload)%4))
    for key,values in [('campaignMagicOffsets',[mapping[o][0] for o in offsets]),('campaignMagicSizes',[0 if o in hot else n for o,n in zip(offsets,sizes)])]:
        h=re.sub(r'('+key+r'\[\]=\{)[^}]+',lambda m:m[1]+','.join(map(str,values)),h)
    (out/'hot_magic_codec.h').write_text(h)
    (out/'hot-magic.bin').write_bytes(payload)
    (out/'hot_magic_bank.s').write_text((root/'campaign/magic_bank.s').read_text().replace('campaign/magic-pixels.bin','build/hot-magic.bin'))
    # Acid puddles are small but the original DEFLATE tree is expensive
    # to rebuild when many such effects overlap. Keep the same row stride.
    text=(root/'campaign/spitter_art.h').read_text()
    prefix,body=text.split('static const SpitFrame spitFrames[]={')
    desc,pixels=body.split('static const u8 spitPixels[]={')
    old=bytes(map(int,re.findall(r'\d+',pixels)))
    puddle=int(re.search(r'#define SPIT_ACIDPUD1 (\d+)',prefix)[1])
    data=bytearray()
    records=[]
    for i,r in enumerate(re.findall(r'\{([^{}]+)\}',desc)):
        off,n,w,t,x,y=map(int,r.split(','))
        piece=old[off:off+n]
        if i>=puddle:
            piece=zlib.decompress(piece,-15)
            assert len(piece)==w*t
            n=0
        assert len(data)<65536
        records.append('{%d,%d,%d,%d,%d,%d}'%(len(data),n,w,t,x,y))
        data.extend(piece)
    (out/'hot_spitter.h').write_text(prefix+'static const SpitFrame spitFrames[]={\n'+',\n'.join(records)+'};\nstatic const u8 spitPixels[]={'+','.join(map(str,data))+'};\n')
    print('Direct effect bank growth:',len(payload)-len(bank),len(data)-len(old))
