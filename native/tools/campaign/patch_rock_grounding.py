"""Append grounded rock rows to the current town bank without rebuilding other art."""
from pathlib import Path
import sys,re,struct,json,hashlib
from PIL import Image
R=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(R),str(R/'tools'),str(R/'tools/vendor/mpyq')]
from rock_grounding import rock_image,rock_contact

def values(header,name,width):
    m=re.search(r'\b'+name+r'\[[^;]+?=\{(.*?)\};',header,re.S);assert m,name
    v=list(map(int,re.findall(r'-?\d+',m[1])));assert len(v)%width==0
    return [v[i:i+width]for i in range(0,len(v),width)]

def replace(header,name,rows):
    m=re.search(r'(\b'+name+r'\[[^;]+?=\{)(.*?)(\};)',header,re.S);assert m
    body=','.join('{'+','.join(map(str,r))+'}'for r in rows)
    return header[:m.start(2)]+body+header[m.end(2):]

def source(mpq,header):
    import mpyq
    from extract_assets import read_mpq
    from build_native_props import groups
    from town_access import select
    arc=mpyq.MPQArchive(str(mpq),listfile=False)
    f={n:read_mpq(arc,'levels\\towndata\\'+n)for n in ['town.til','town.sol','sector1s.dun','sector2s.dun','sector3s.dun','sector4s.dun']}
    grid=[[0]*96 for _ in range(96)]
    for sec,ox,oy in [(1,46,46),(2,46,0),(3,0,46),(4,0,0)]:
        data=f[f'sector{sec}s.dun'];w,h=struct.unpack_from('<HH',data)
        for y in range(h):
            for x in range(w):
                n=struct.unpack_from('<H',data,4+(y*w+x)*2)[0]
                ids=[v+1for v in struct.unpack_from('<4H',f['town.til'],(n-1)*8)]if n else[0]*4
                for k,v in enumerate(ids):grid[oy+2*y+(k>>1)][ox+2*x+(k&1)]=v
    b=values(header,'townBuildingIds',6400)[0];b=[b[(79-z)*80+x]for z in range(80)for x in range(80)]
    selected,*_=select(list(groups(grid,b)),grid,b,f['town.sol'])
    return grid,f['town.sol'],[p for p,k in selected if k==1]

def main():
    hp=R/'campaign/town_assets.h';bp=R/'campaign/town-bank.bin';header=hp.read_text()
    if '#define TOWN_ROCK_GROUNDED 1' in header:
        print('Already grounded; no files changed');return
    bank=bytearray(bp.read_bytes());original=bytes(bank);frames=values(header,'townNativePropFrames',8);props=values(header,'townNativeProps',4)
    grid,sol,rocks=source(sys.argv[1],header);indices=[i for i,p in enumerate(props)if p[3]==1];assert len(rocks)==len(indices)==105
    backup=R/'build/town-rock-grounding';backup.mkdir(exist_ok=True)
    (backup/'town_assets.before.h').write_text(header);(backup/'town-bank.before.bin').write_bytes(original)
    seen={};row_cache={};collisions=[];release=set();report=[]
    def add(data):
        while len(bank)%4:bank.append(0)
        offset=len(bank);bank.extend(data);return offset
    for positions,i in zip(rocks,indices):
        p=props[i];idx=p[2];key=tuple(grid[z+8][x+8]for x,z in positions)
        if idx not in seen:
            f=frames[idx];im=Image.new('P',(f[2],f[3]),255)
            for y in range(f[3]):
                offset,a,b=struct.unpack_from('<IHH',original,f[0]+8*y)
                for x,v in enumerate(original[offset:offset+b-a],a):im.putpixel((x,y),v)
            body,ax,ay,radius=rock_image(im,key,255)
            # Every kept pixel originates at the same native composite pixel.
            size,outline=__import__('rock_grounding').ROCK_OUTLINES[key]
            raw=body.tobytes();table=bytearray()
            for y in range(body.height):
                line=raw[y*body.width:(y+1)*body.width];solid=[x for x,v in enumerate(line)if v!=255]
                a=min(solid)if solid else 0;b=max(solid)+1 if solid else 0;span=line[a:b]
                if span not in row_cache:row_cache[span]=add(span)
                table.extend(struct.pack('<IHH',row_cache[span],a,b))
            frames[idx]=[add(table),len(table),body.width,body.height,ax,ay,0,body.height]
            seen[idx]=(radius,key)
        radius,first_key=seen[idx];assert key==first_key
        wx,wz,cells=rock_contact(positions,grid,sol);old=p[:];p[0]=wx;p[1]=wz
        collisions.append([wx,wz,radius]);release.update(cells)
        report.append(dict(source=list(key),frame=idx,old_anchor=old[:2],anchor=[wx,wz],radius=radius,released_cells=cells))
    water=values(header,'townWaterCells',6400)[0];assert all(not water[c]for c in release)
    header=replace(header,'townNativePropFrames',frames);header=replace(header,'townNativeProps',props)
    header+='\n#define TOWN_ROCK_GROUNDED 1\nstatic const short townRockCollision[][3]={'+','.join('{'+','.join(map(str,r))+'}'for r in collisions)+'};\n'
    header+='static const u16 townRockReleasedCells[]={'+','.join(map(str,sorted(release)))+'};\n'
    assert bytes(bank[:len(original)])==original
    hp.write_text(header);bp.write_bytes(bank)
    meta=dict(instances=len(collisions),frames=len(seen),released_cells=len(release),bank_added_bytes=len(bank)-len(original),original_bank_sha256=hashlib.sha256(original).hexdigest(),ground_mask='reviewed original body silhouettes; source pixels unchanged',footprint='camera-independent circle, radius twice native body width',rocks=report)
    (R/'campaign/rock-grounding.json').write_text(json.dumps(meta,indent=2)+'\n')
    for filename in ['town-assets.json','native-props.json']:
        path=R/'campaign'/filename;data=json.loads(path.read_text());data['rock_grounding']={k:v for k,v in meta.items()if k!='rocks'}
        if filename=='town-assets.json':data['bytes']=len(bank)
        path.write_text(json.dumps(data,indent=2)+'\n')
    print(json.dumps({k:v for k,v in meta.items()if k!='rocks'},indent=2))
if __name__=='__main__':main()
