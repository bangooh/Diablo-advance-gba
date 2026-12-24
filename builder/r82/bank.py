"""Repack the original MPQ king at 1:1 with the two retail translations."""
from pathlib import Path
import sys,struct,subprocess,ctypes
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'builder/codec'),str(ROOT/'native/tools/campaign'),str(ROOT/'native')]
import mpyq,dclimplode,pose_codec
from mpq_read import read_mpq
from build_monsters import decode
BASE=0x71ba78
META=0xb89e4
LENS=0xfbc64
FIRST,END=10224,10688
def align(n):return (n+3)&~3
def fast(raw,w,h):
    data=bytearray(raw)
    if len(data)%2:data.append(0)
    for y in range(h):
        row=raw[y*w:y*w+w]
        lo=w-len(row.lstrip(b'\xff'))
        data.extend((lo,max(lo,len(row.rstrip(b'\xff')))))
    return bytes(data)
def codec(tmp):
    (tmp/'pose_table.inc').write_text(','.join(map(str,pose_codec.table)))
    so=tmp/'check.so'
    subprocess.run(['cc','-O3','-shared','-fPIC','-I',str(tmp),str(ROOT/'native/campaign/fast_decode.c'),'-o',str(so)],check=True)
    f=ctypes.CDLL(str(so)).campaignFastDecode
    def check(src,size):
        b=ctypes.create_string_buffer(size)
        assert f(b,size,src,len(src))==0
        return b.raw
    return check
def king_data(colors,path,check):
    a=mpyq.MPQArchive(str(path),listfile=False)
    def get(n):return read_mpq(a,n.replace('/','\\'))
    pal=get('Levels/L1Data/L1.PAL')
    white=get('Monsters/SkelAxe/White.TRN')
    general=get('Monsters/Monsters/GENRL.TRN')
    rgb=[tuple(((c>>s)&31)*255//31 for s in (0,5,10)) for c in colors]
    trans=[general[i if i!=255 else 0] for i in white]
    lut=[min(range(168),key=lambda j:sum((rgb[j][k]-pal[3*i+k])**2 for k in range(3))) if i!=255 else 0 for i in trans]
    indices={};cache={};frames={}
    for letter,count in zip('NWAHDS',[8,6,16,6,16,6]):
        for group in decode(get('Monsters/SKing/SKing'+letter+'.CL2'),160):
            for height,rows in group[:count]:
                pts=[(x,y) for y,row in enumerate(rows) for x,v in enumerate(row) if v>=0]
                xx,yy=zip(*pts);x0,x1=min(xx),max(xx)+1;y0,y1=min(yy),max(yy)+1
                w,h=x1-x0,y1-y0
                fy=max((y for x,y in pts if abs(x-80)<=24),default=y1-1)
                fx=min((x for x,y in pts if y==fy),key=lambda x:abs(x-80),default=80)
                raw=bytes(indices.setdefault(lut[v],len(indices)) if v>=0 else 255 for row in rows[y0:y1] for v in row[x0:x1])
                key=w,h,raw
                if key not in cache:
                    data=fast(raw,w,h);blob=pose_codec.encode(data,w,h)
                    assert len(data)<=38400 and check(blob,len(data))==data
                    cache[key]=blob
                frames[FIRST+len(frames)]=(cache[key],(w,h,80-x0,height-y0,fx-x0,fy-y0))
    assert len(frames)==END-FIRST and len(indices)<255
    palette=bytes(indices).ljust(256,b'\0')
    a.file.close()
    print('king',len(indices),'colors',len(cache),'poses',sum(align(len(b)) for b in cache.values()),flush=True)
    return frames,palette
LIMIT=0xc3b350  # Leave the R81 Diablo fast-row range and its threshold intact.
START=0x56613c
CODE=BASE
SPACE=4096
def repack(rom,path,tmp):
    check=codec(tmp)
    colors=struct.unpack_from('<168H',rom,0x8f0d0)
    frames,rom[1081524:1081780]=king_data(colors,path,check)
    hits=impact_data(colors,path,check);print("impact",len(hits),flush=True)
    units={};refs={};tables={};sizes={}
    def unit(o,n,w,h):
        if o>=LIMIT:return
        assert o+(n&32767)<=LIMIT
        if o in units:assert units[o]==(n,w,h)
        units[o]=(n,w,h)
    for i in range(17192):
        off,w,h=struct.unpack_from('<IHH',rom,META+i*16)
        n=struct.unpack_from('<H',rom,LENS+2*i)[0]
        if i in frames:continue
        assert not START<=off<0x5ae174
        if n:unit(off,n,w,h)
        else:
            rows=[]
            for y in range(0,h,32):
                a,b,c=struct.unpack_from('<IHH',rom,BASE+off+8*(y//32))
                unit(a,b,w,c);rows.append((a,b,c))
            tables[off]=rows
        refs[i]=off
    bank=bytes(rom[BASE:BASE+LIMIT])
    replacements={};choices=[]
    for off,(n,w,h) in units.items():
        data=bank[off:off+(n&32767)]
        if not n&32768 or data[0] not in (16,17):continue
        size=((w*h+1)&~1)+h*2
        # Keep every direct-ROM row in its original fast format.
        decoded=check(data,size)
        blob=pose_codec.encode(decoded,w,h)
        if not blob or align(len(blob))>=align(len(data)):continue
        if check(blob,size)!=decoded:continue
        gain=align(len(data))-align(len(blob))
        choices.append((-gain/(w*h),off,gain,blob))
    needed=SPACE+len(hits)+sum(align(len(b)) for b in set(b for b,meta in frames.values()))+sum(align(n&32767) for n,w,h in units.values())+sum(len(rows)*8 for o,rows in tables.items() if o<LIMIT)-LIMIT
    for _,off,gain,blob in sorted(choices):
        if needed<=0:break
        replacements[off]=blob
        needed-=gain
    print('repacked',len(replacements),'lossless blocks, bytes free',-needed,flush=True)
    if needed>0:raise ValueError('Insufficient space for this input')
    payload=bytearray(SPACE)+hits;mapping={};ks={}
    def append(blob):
        off=len(payload)
        payload.extend(blob);payload.extend(bytes(-len(payload)%4))
        return off
    for off in sorted(set(units)|{x for x in tables if x<LIMIT}):
        if off in tables:mapping[off]=append(bytes(8*len(tables[off])));continue
        n,w,h=units[off]
        data=replacements.get(off,bank[off:off+(n&32767)])
        mapping[off]=append(data);sizes[off]=32768+len(data) if off in replacements else n
    for i,(blob,meta) in frames.items():
        if blob not in ks:ks[blob]=append(blob)
        struct.pack_into('<IHHhhhh',rom,META+16*i,ks[blob],*meta)
        struct.pack_into('<H',rom,LENS+2*i,len(blob)|32768)
    for i,o in refs.items():
        struct.pack_into('<I',rom,META+16*i,mapping.get(o,o))
        if o in sizes:struct.pack_into('<H',rom,LENS+i*2,sizes[o])
    for off,rows in tables.items():
        for j,(a,b,c) in enumerate(rows):
            args=(mapping.get(a,a),sizes.get(a,b),c)
            if off<LIMIT:struct.pack_into('<IHH',payload,mapping[off]+8*j,*args)
            else:struct.pack_into('<IHH',rom,BASE+off+8*j,*args)
    assert len(payload)<=LIMIT
    rom[BASE:BASE+LIMIT]=payload.ljust(LIMIT,b'\0')

def impact_data(colors,path,check):
    a=mpyq.MPQArchive(str(path),listfile=False)
    pal=read_mpq(a,r'Levels\L1Data\L1.PAL')
    rgb=[tuple(((c>>s)&31)*255//31 for s in (0,5,10)) for c in colors]
    lut=[min(range(168),key=lambda j:sum((rgb[j][k]-pal[i*3+k])**2 for k in range(3))) for i in range(256)]
    lut[0]=0
    poses=[]
    for folder,base in [('Warrior','WLS'),('Rogue','RLB'),('Sorceror','SLT')]:
        for tier in 'LMH':
            code=base[0]+tier+base[2]
            groups=decode(read_mpq(a,fr'PlrGFX\{folder}\{code}\{code}HT.CL2'),96)
            for g in groups:
                for k in [0,len(g)//2,len(g)-1]:
                    ht,rows=g[k]
                    pts=[(x,y) for y,row in enumerate(rows) for x,v in enumerate(row) if v>=0]
                    xx,yy=zip(*pts);x0,x1=min(xx),max(xx)+1;y0,y1=min(yy),max(yy)+1
                    w,h=x1-x0,y1-y0
                    raw=bytes(lut[v] if v>=0 else 255 for row in rows[y0:y1] for v in row[x0:x1])
                    data=fast(raw,w,h);blob=pose_codec.encode(data,w,h)
                    assert check(blob,len(data))==data
                    poses.append((blob,w,h,48-x0,ht-6-y0))
    assert len(poses)==216
    head=bytearray();body=bytearray()
    for b,w,h,x,y in poses:
        head.extend(struct.pack('<IHBBhh',BASE+SPACE+12*len(poses)+len(body),len(b)|32768,w,h,x,y))
        body.extend(b);body.extend(bytes(-len(body)%4))
    a.file.close()
    return head+body
