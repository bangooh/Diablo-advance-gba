"""Lossless campaign wall column sharing for the upright ARM sampler."""
from pathlib import Path
import struct

def build(root: Path):
    out=root/'build'
    raw=(root/'campaign/region-walls.bin').read_bytes()
    assert len(raw)%2560==0
    ids={}
    offsets=[]
    pool=bytearray()
    for i in range(0,len(raw),2560):
        for x in range(32):
            col=raw[i+x:i+2560:32]
            if col not in ids:
                n=len(ids)
                if n%32==0:pool.extend(bytes(2560))
                at=n//32*2560+n%32
                pool[at:at+2560:32]=col
                ids[col]=at
            offsets.append(ids[col])
    # Keep the same 32-byte stride used by the ARM loop. Each table entry
    # is relative to the start of the packed bank, including the index.
    base=4*len(offsets)
    payload=struct.pack('<%dI'%len(offsets),*(base+i for i in offsets))+pool
    assert len(payload)<len(raw)
    (out/'region-columns.bin').write_bytes(payload)
    asm=(root/'campaign/region_bank.s').read_text().replace('campaign/region-walls.bin','build/region-columns.bin')
    (out/'region-columns.s').write_text(asm)
    print('Wall columns:',len(ids),'of',len(offsets),'saved',len(raw)-len(payload))

def verify(raw,bank):
    for i in range(0,len(raw),2560):
        for x in range(32):
            at=struct.unpack_from('<I',bank,(i//80+x)*4)[0]
            assert bank[at:at+2560:32]==raw[i+x:i+2560:32],(i,x)
    print('PASS all',len(raw)//2560,'wall faces reconstructed from linked ROM')
