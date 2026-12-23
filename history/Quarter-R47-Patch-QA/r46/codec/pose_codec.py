"""Lossless indexed poses. Symbols 0..63 rank colors, 64..79 encode transparent runs."""
import re,struct,ctypes,subprocess
from collections import Counter
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
lengths=[2,3]+[4]*3+[5]*4+[6]*6+[7]*7+[8]*7+[9]*6+[10]*29+[7]+[6]*5+[9]+[10]*9
table=[0]*1024
codes=[0]*80
cursor=0
for n,i in sorted((n,i) for i,n in enumerate(lengths)):
    assert cursor%(1<<(10-n))==0
    code=int(format(cursor,'010b')[::-1],2)
    codes[i]=code
    for j in range(code,1024,1<<n):table[j]=i*16+n
    cursor+=1<<(10-n)
assert cursor==1024 and min(table)>0

def compile_codec():
    assert list(map(int,(ROOT/'campaign/pose_table.inc').read_text().strip().split(',')))==table
    lib=ROOT/'build/pose.so'
    subprocess.run(['cc','-O3','-shared','-fPIC',str(ROOT/'campaign/fast_decode.c'),'-o',str(lib)],check=True)
    fn=ctypes.CDLL(str(lib)).campaignFastDecode
    fn.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint]
    return fn

def encode(data,w=0,h=0):
    pixels=data[:w*h] if w else data
    palette=bytes(k for k,_ in Counter(pixels.replace(b'\xff',b'')).most_common())
    if len(palette)>64:return None
    rank={v:i for i,v in enumerate(palette)}
    result=bytearray(struct.pack('<BBBBBB',33,len(data)&255,len(data)>>8,w,h,len(palette))+palette)
    acc=bits=0
    for m in re.finditer(b'\xff+|[^\xff]+',pixels):
        if pixels[m.start()]==255:
            size=m.end()-m.start();extra=size.bit_length()-1;k=64+extra
            acc|=codes[k]<<bits;bits+=lengths[k]
            acc|=(size-(1<<extra))<<bits;bits+=extra
            while bits>=8:result.append(acc&255);acc>>=8;bits-=8
        else:
            for v in m.group():
                k=rank[v];acc|=codes[k]<<bits;bits+=lengths[k]
                if bits>=8:
                    result.append(acc&255);acc>>=8;bits-=8
                    if bits>=8:result.append(acc&255);acc>>=8;bits-=8
    if bits:result.append(acc)
    result.extend(b'\0\0')
    return bytes(result)

def repack(root,goal=2320000):
    """Repack only the derived monster bank. Keep direct ROM rows and prefer cold poses."""
    out=root/'build'
    header=(out/'combat_monsters.h').read_text()
    bank=(out/'combat-monsters.bin').read_bytes()
    frames=[list(map(int,re.findall(r'-?\d+',s))) for s in re.findall(r'\{([^{}]+)\}',header.split('monsterFrames[]={')[1].split('};')[0])]
    sizes=list(map(int,re.search(r'campaignFrameBytes\[\]=\{([^}]+)',header)[1].split(',')))
    units={};strips={};hot=set();priority=set()
    for (o,w,h,*_),n in zip(frames,sizes):
        if n:units[o]=(n,w,h)
        else:
            for y in range(0,h,32):
                at=o+8*(y//32)
                a,b,c=struct.unpack_from('<IHH',bank,at)
                units[a]=(b,w,c);strips[at]=a
    for kind,line in enumerate(header.split('monsterTypes[]={')[1].split('};')[0].strip().splitlines()[:105]):
        for action,(a,n,_) in enumerate(re.findall(r'\{(\d+),(\d+),(\d+)\}',line)):
            if kind not in (50,56,64,68,76,84,92,96) and action not in (1,2):continue
            for f in frames[int(a):int(a)+8*int(n)]:
                target=priority if kind in (50,56,64,68,76,84,92,96) else hot
                target.add(f[0])
                for y in range(0,f[2],32):
                    if f[0]+y//32*8 in strips:target.add(strips[f[0]+y//32*8])
    decode=compile_codec()
    offers=[]
    for o,(n,w,h) in units.items():
        if not n&32768 or bank[o] not in (16,17):continue
        size=((w*h+1)&~1)+2*h
        dst=ctypes.create_string_buffer(size)
        n&=32767
        assert decode(dst,size,bank[o:o+n],n)==0
        raw=dst.raw
        p=encode(raw,w,h)
        if not p:continue
        gain=((n+3)&~3)-((len(p)+3)&~3)
        if gain<=0:continue
        assert not decode(dst,size,p,len(p))
        if dst.raw!=raw:continue
        offers.append((2 if o in priority else int(o in hot),-gain/size,o,gain,p))
    saved=0;chosen={}
    for _,_,o,gain,p in sorted(offers):
        if saved>=goal:break
        chosen[o]=p;saved+=gain
    payload=bytearray();mapping={};cursor=0
    for o in sorted(set(units)|set(strips)):
        assert o>=cursor
        payload.extend(bank[cursor:o]);mapping[o]=len(payload);cursor=o
        if o in chosen:
            payload.extend(chosen[o]);payload.extend(bytes(-len(payload)%4))
            cursor+=((units[o][0]&32767)+3)&~3
    payload.extend(bank[cursor:])
    for at,o in strips.items():
        struct.pack_into('<I',payload,mapping[at],mapping[o])
        if o in chosen:struct.pack_into('<H',payload,mapping[at]+4,len(chosen[o])|32768)
    for i,f in enumerate(frames):
        o=f[0];f[0]=mapping[o]
        if o in chosen:sizes[i]=len(chosen[o])|32768
    assert len(bank)-len(payload)==saved
    header=re.sub(r'(monsterFrames\[\]=\{).*?(\};)',lambda m:m[1]+','.join('{'+','.join(map(str,f))+'}' for f in frames)+m[2],header,count=1,flags=re.S)
    header=re.sub(r'(campaignFrameBytes\[\]=\{).*?(\};)',lambda m:m[1]+','.join(map(str,sizes))+m[2],header,count=1,flags=re.S)
    (out/'combat_monsters.h').write_text(header)
    (out/'combat-monsters.bin').write_bytes(payload)
    print('Verified lossless pose blocks',len(chosen),'saving',saved)
