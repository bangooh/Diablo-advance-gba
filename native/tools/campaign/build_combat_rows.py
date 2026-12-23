"""Promote late dungeon sprite poses to native ROM rows without editing source banks."""
from pathlib import Path
import ctypes, re, struct, subprocess, zlib

def build(root: Path, budget=221000):
    src=root/'campaign'
    out=root/'build'
    header=(src/'monster_assets.h').read_text()
    bank=(src/'monster-pixels.bin').read_bytes()
    frames=[list(map(int,re.findall(r'-?\d+',s))) for s in re.findall(r'\{([^{}]+)\}',header.split('monsterFrames[]={')[1].split('};')[0])]
    sizes=list(map(int,re.search(r'campaignFrameBytes\[\]=\{([^}]+)',header)[1].split(',')))
    assert len(frames)==len(sizes)
    assert max(f[1] for f in frames)<150
    lib=out/'combat-rows.so'
    subprocess.run(['cc','-shared','-fPIC','-O2',str(src/'fast_decode.c'),str(root/'tools/campaign/lz11_opt.c'),str(root/'tools/campaign/lz11.c'),str(src/'direct_rows.c'),'-o',str(lib)],check=True)
    codec=ctypes.CDLL(str(lib))
    for fn in (codec.campaignFastDecode,codec.campaignDecodeRows):
        fn.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint]
    # Knight / Counselor variants share their animation sources. Prioritize
    # repeated casts and forward melee approaches, then side and rear poses.
    encode=codec.campaign_lz11_opt
    encode.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p]
    ranks={}
    latency={}
    for kind,line in enumerate(header.split('monsterTypes[]={')[1].split('};')[0].splitlines()):
        if kind not in (84,92): continue
        for action,(a,n,_) in enumerate(re.findall(r'\{(\d+),(\d+),(\d+)\}',line)):
            # Death animations can burst through the entire cache in a
            # single fight. Never use the slow inflater for a hot pose.
            if action in (1,4):
                for d in range(8):
                    for i in range(int(a)+int(n)*d,int(a)+int(n)*(d+1)):
                        if 0<sizes[i]<32768:
                            latency[frames[i][0]]=(sizes[i],0 if action==1 else 1+[1,0,7,2,6,3,5,4].index(d))
            if action not in (0,1,2,3): continue
            for d in range(8):
                rank=({2:0,0:2,3:5,1:6} if kind==92 else {2:1,1:1,3:3,0:4})[action]
                if d not in (0,1,7):rank+=3 if d in (2,6) else 5
                for i in range(int(a)+int(n)*d,int(a)+int(n)*(d+1)):
                    key=frames[i][0]
                    ranks[key]=min(ranks.get(key,99),rank)
    # Leave descriptors and strip data in their original order, relocating
    # their offsets by the exact amount of new data preceding them.
    units={};strips={}
    for (off,w,h,*_),n in zip(frames,sizes):
        if not n:
            for y in range((h+31)//32):
                at=off+8*y
                strips[at]=struct.unpack_from('<I',bank,at)[0]
        elif off in ranks and n&32768 and bank[off] in (16,17):
            units[off]=(w,h,n&32767)
    def direct_rows(raw,w,h):
        length=len(raw)
        bounds=raw[-2*h:]
        packed=bytearray(bytes([32])+length.to_bytes(3,'little')+struct.pack('<HH',w,h)+bounds+bytes(2*h))
        if len(packed)<w:packed.extend(bytes(w-len(packed)))
        for y in range(h):
            lo,hi=bounds[2*y:2*y+2]
            struct.pack_into('<H',packed,8+2*h+2*y,len(packed))
            packed.extend(raw[y*w+lo:y*w+hi])
        if len(packed)>=32768:return None
        data=bytes(packed)
        dst=ctypes.create_string_buffer(length)
        assert codec.campaignDecodeRows(dst,length,data,len(data))==0
        assert dst.raw[:w*h]==raw[:w*h] and dst.raw[-2*h:]==bounds
        return data
    candidates=[]
    for off,(w,h,n) in units.items():
        length=((w*h+1)&~1)+2*h
        dst=ctypes.create_string_buffer(length)
        assert codec.campaignFastDecode(dst,length,bank[off:off+n],n)==0
        raw=dst.raw
        data=direct_rows(raw,w,h)
        if data is None:continue
        cost=(len(data)-n+3)&~3
        candidates.append((ranks[off],cost/(w*h),off,cost,data))
    growth=0
    chosen={}
    for _,_,off,cost,data in sorted(candidates):
        if growth+cost<=min(175000,budget):
            chosen[off]=data
            growth+=cost
    rows=len(chosen)
    buf=ctypes.create_string_buffer(65536)
    dims={f[0]:f[1:3] for f in frames}
    for off,(n,rank) in sorted(latency.items(),key=lambda item:(item[1][1],item[0])):
        raw=zlib.decompress(bank[off:off+n],-15)
        # The fast decoder consumes padded pixels followed by row bounds.
        w,h=dims[off]
        assert len(raw)==w*h
        expanded=bytearray(raw)
        if len(raw)&1:expanded.append(0)
        for y in range(h):
            row=raw[y*w:y*w+w]
            lo=w-len(row.lstrip(b'\xff'))
            hi=max(lo,len(row.rstrip(b'\xff')))
            expanded.extend((lo,hi))
        raw=bytes(expanded)
        assert len(raw)==((w*h+1)&~1)+2*h
        size=encode(raw,len(raw),buf)
        assert 0<size<32768
        cost=(size-n+3)&~3
        if growth+cost>budget:continue
        data=buf.raw[:size]
        dst=ctypes.create_string_buffer(len(raw))
        assert codec.campaignFastDecode(dst,len(raw),data,size)==0 and dst.raw==raw
        chosen[off]=data
        units[off]=(0,0,n)
        growth+=cost
    print('Verified fast poses:',len(chosen)-rows,'of',len(latency))
    # Keep ordinary and unique actors on the same frame pointers. Spend
    # remaining space on full-frame deflate misses in dense packs. Direct
    # spans bypass the arena; the next tier retains a bounded LZ decoder.
    if budget>270000:
        # Repack older LZ streams from the caster and boss banks. A
        # descriptor and a full frame can both reference the same source.
        sources={}
        for (off,w,h,*_),n in zip(frames,sizes):
            if n:
                sources[off]=(w,h,n)
            else:
                for j in range((h+31)//32):
                    a,b,t=struct.unpack_from('<IHH',bank,off+8*j)
                    sources[a]=(w,t,b)
        cold=set()
        hot=set()
        for kind,line in enumerate(header.split('monsterTypes[]={')[1].split('};')[0].splitlines()):
            if kind not in (76,92,96):continue
            for action,(first,count,_) in enumerate(re.findall(r'\{(\d+),(\d+),(\d+)\}',line)):
                if kind==76 and action!=2:continue
                target=hot if kind==76 else cold
                for i in range(int(first),int(first)+8*int(count)):
                    # Full attack poses on the four cardinal axes
                    # consume the most arena space among the pack attacks.
                    if kind==76 and (not sizes[i] or (i-int(first))//int(count) not in (0,2,4,6)):continue
                    off,w,h=frames[i][:3]
                    if sizes[i]:target.add(off)
                    else:target.update(strips[off+j*8] for j in range((h+31)//32))
        def unpack(off):
            w,h,b=sources[off]
            length=((w*h+1)&~1)+2*h
            dst=ctypes.create_string_buffer(length)
            assert codec.campaignFastDecode(dst,length,bank[off:off+(b&32767)],b&32767)==0
            return dst.raw
        saved=0
        for off in sorted(cold-chosen.keys()-hot):
            w,h,b=sources[off]
            if not b&32768 or bank[off] not in (16,17):continue
            raw=unpack(off)
            size=encode(raw,len(raw),buf)
            assert 0<size<32768
            cost=(size-(b&32767)+3)&~3
            if cost>=0:continue
            data=buf.raw[:size]
            dst=ctypes.create_string_buffer(len(raw))
            assert codec.campaignFastDecode(dst,len(raw),data,size)==0 and dst.raw==raw
            chosen[off]=data
            units[off]=(w,h,b&32767)
            saved-=cost
        growth-=saved
        print('Savings after repacking',saved,flush=True)
        # Promote the largest decoded areas per extra ROM byte first.
        candidates=[]
        for off in sorted(hot-chosen.keys()):
            w,h,b=sources[off]
            if not b&32768 or bank[off] not in (16,17):continue
            data=direct_rows(unpack(off),w,h)
            if not data:continue
            cost=(len(data)-(b&32767)+3)&~3
            candidates.append((cost/(w*h),off,cost,data))
        used=0
        for _,off,cost,data in sorted(candidates):
            if used+cost>max(0,saved-10000):continue
            w,h,b=sources[off]
            units[off]=(w,h,b&32767)
            chosen[off]=data
            used+=cost
            growth+=cost
        print('Promoted strip bytes',used,flush=True)
        priority={(76,1):0,(76,5):0,(76,3):0,(64,1):1,(64,0):1,(64,2):2,(50,2):3,(50,5):4,(50,3):7,(56,5):6,
                  (56,1):2,(56,2):3,(64,3):8,(38,1):5,(38,2):6,
                  (56,3):8,(64,5):8,(68,1):9,(38,3):10}
        pending={}
        for k,line in enumerate(header.split('monsterTypes[]={')[1].split('};')[0].splitlines()):
            for action,(first,count,_) in enumerate(re.findall(r'\{(\d+),(\d+),(\d+)\}',line)):
                rank=priority.get((k,action))
                if rank is None:continue
                for i in range(int(first),int(first)+8*int(count)):
                    # Retain complete early-floor walk/attack sets before
                    # upgrading secondary actions seen in later packs.
                    direction=(i-int(first))//int(count)
                    if (k,action)==(50,3) and direction!=1:continue
                    if (k,action)==(56,5) and direction not in (0,6):continue
                    off=frames[i][0]
                    if (k,action)==(64,0) and sizes[i]&32768 and off not in chosen:
                        pending[off]=(rank,sizes[i]&32767)
                    elif 0<sizes[i]<32768 and off not in chosen:
                        pending[off]=(rank,sizes[i])
        direct=lz=0
        for off,(rank,n) in sorted(pending.items(),key=lambda item:item[1][0]):
            w,h=dims[off]
            if sources[off][2]&32768:
                pixels=unpack(off)[:w*h]
            else:pixels=zlib.decompress(bank[off:off+n],-15)
            assert len(pixels)==w*h
            raw=bytearray(pixels)
            if len(raw)&1:raw.append(0)
            for y in range(h):
                row=pixels[y*w:(y+1)*w]
                lo=w-len(row.lstrip(b'\xff'))
                raw.extend((lo,max(lo,len(row.rstrip(b'\xff')))))
            raw=bytes(raw)
            assert len(raw)<=38400
            if rank<=1:
                data=direct_rows(raw,w,h)
                assert data
            else:
                size=encode(raw,len(raw),buf)
                assert 0<size<32768
                data=buf.raw[:size]
                dst=ctypes.create_string_buffer(len(raw))
                assert codec.campaignFastDecode(dst,len(raw),data,size)==0 and dst.raw==raw
            cost=(len(data)-n+3)&~3
            if growth+cost>budget:continue
            if rank<=1:direct+=1
            else:lz+=1
            chosen[off]=data
            units[off]=(w,h,n)
            growth+=cost
        print('Pack poses: direct',direct,'fast',lz,'of',len(pending))
    assert not chosen.keys() & strips.keys()
    payload=bytearray()
    mapping={}
    cursor=0
    for off in sorted({f[0] for f in frames}|set(strips)|set(strips.values())):
        assert off>=cursor
        payload.extend(bank[cursor:off])
        mapping[off]=len(payload)
        cursor=off
        if off in chosen:
            data=chosen[off]
            n=units[off][2]
            payload.extend(data)
            payload.extend(bytes((n-len(data))%4))
            cursor+=n
    payload.extend(bank[cursor:])
    for at,off in strips.items():
        struct.pack_into('<I',payload,mapping[at],mapping[off])
        if off in chosen:
            struct.pack_into('<H',payload,mapping[at]+4,len(chosen[off])|32768)
    for i,f in enumerate(frames):
        off=f[0]
        f[0]=mapping[off]
        if off in chosen:sizes[i]=len(chosen[off])|32768
        elif sizes[i]:
            n=sizes[i]&32767
            assert payload[f[0]:f[0]+n]==bank[off:off+n]
    assert len(payload)==len(bank)+growth
    header=re.sub(r'(monsterFrames\[\]=\{).*?(\};)',lambda m:m[1]+','.join('{'+','.join(map(str,f))+'}' for f in frames)+m[2],header,count=1,flags=re.S)
    header=re.sub(r'(campaignFrameBytes\[\]=\{).*?(\};)',lambda m:m[1]+','.join(map(str,sizes))+m[2],header,count=1,flags=re.S)
    (out/'combat_monsters.h').write_text(header)
    (out/'combat-monsters.bin').write_bytes(payload)
    (out/'combat_bank.s').write_text((src/'monster_bank.s').read_text().replace('campaign/monster-pixels.bin','build/combat-monsters.bin'))
    print('Verified direct monster frames:',rows,'additional bytes:',growth)
