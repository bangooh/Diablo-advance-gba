"""Import every ordinary Cathedral L1 candidate from the original data table.

Original CL2 canvas anchors are retained even when frames are tightly cropped.
Run with a legally supplied spawn.mpq/DIABDAT.MPQ. Pillow is needed only here.
"""
from pathlib import Path
import argparse, hashlib, json, re, struct, sys
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / 'tools'))
sys.path.insert(0, str(ROOT / 'tools/vendor/mpyq'))
from mpq_read import read_mpq
import mpyq

def fields(line):
    return [s.strip() for s in re.split(r',(?=(?:[^\"]*\"[^\"]*\")*[^\"]*$)(?![^{}]*\})', line.strip().strip('{}, '))]

def records():
    recipe = ROOT / 'roster.json'
    if recipe.exists():
        return json.loads(recipe.read_text())['cathedral']
    result = []
    for line in (ROOT/'reference/monstdat.cpp').read_text().splitlines():
        if '"Monsters' not in line or 'AI_' not in line:
            continue
        f = fields(line)
        if len(f) != 34 or f[11] != '1':
            continue
        path = json.loads(f[2])
        name = json.loads(f[10])
        if 'FalSpear' in path: name += ' (spear)'
        if 'FalSword' in path: name += ' (sword)'
        if 'SkelAxe' in path: name += ' (axe)'
        result.append(dict(name=name, path=path, width=int(f[0]),
            translation=json.loads(f[7]) if f[7] != 'NULL' else None,
            frames=list(map(int, re.findall(r'\d+',f[8]))),
            rates=list(map(int,re.findall(r'\d+',f[9]))),
            level=int(f[13]), hp=[int(f[14]),int(f[15])], ai=f[16],
            intelligence=int(f[18]), hit=int(f[19]), attack_frame=int(f[20]),
            damage=[int(f[21]),int(f[22])], armor=int(f[27]), xp=int(f[33])))
    assert len(result)==6, [(r['name'],r['path']) for r in result]
    return result

def decode(data, width):
    groups=[]
    for offset in struct.unpack_from('<8I',data):
        n=struct.unpack_from('<I',data,offset)[0]
        offsets=struct.unpack_from('<'+'I'*(n+1),data,offset+4)
        group=[]
        for a,b in zip(offsets,offsets[1:]):
            frame=data[offset+a:offset+b]; pos=struct.unpack_from('<H',frame)[0]; pixels=[]
            while pos<len(frame):
                run=frame[pos];pos+=1
                if run<128:pixels.extend([-1]*run)
                elif 256-run<=65:
                    count=256-run;pixels.extend(frame[pos:pos+count]);pos+=count
                else:pixels.extend([frame[pos]]*(191-run));pos+=1
            assert len(pixels)%width==0
            height=len(pixels)//width
            rows=[pixels[y*width:(y+1)*width] for y in reversed(range(height))]
            group.append((height,rows))
        groups.append(group)
    return groups

def normalize_translation(table):
    """Match Devilution InitMonsterTRN: TRN output 255 means opaque black."""
    assert len(table)==256
    return bytes(0 if value==255 else value for value in table)

def main():
    ap=argparse.ArgumentParser();ap.add_argument('mpq');args=ap.parse_args()
    archive=mpyq.MPQArchive(args.mpq,listfile=False)
    pal=(ROOT/'L1.PAL').read_bytes()
    text=(ROOT/'assets.h').read_text()
    gba=list(map(int,re.search(r'palette\[.*?\]\s*=\s*\{([^}]+)',text).group(1).split(',')))
    colors=[((c&31)*255//31,((c>>5)&31)*255//31,((c>>10)&31)*255//31) for c in gba]
    mapping=[min(range(168),key=lambda j:sum((colors[j][k]-pal[i*3+k])**2 for k in range(3))) for i in range(256)]
    roster=records();bank=bytearray();frames=[];files=[];animations=[];translation_rules=[]
    sheet=Image.new('RGB',(8*112,6*126),(18,18,24));draw=ImageDraw.Draw(sheet)
    for t,r in enumerate(roster):
        trn=read_mpq(archive,r['translation']) if r['translation'] else bytes(range(256))
        if r['translation']:
            files.append({'path':r['translation'],'sha256':hashlib.sha256(trn).hexdigest()})
            translation_rules.append({'path':r['translation'],'black_source_indices':[i for i,v in enumerate(trn) if v==255]})
            trn=normalize_translation(trn)
        anim=[]
        for st,letter in enumerate('nw ahds'.replace(' ','')):
            count=r['frames'][st]
            if not count:anim.append((0,0,1));continue
            name=r['path'].replace('%c',letter);data=read_mpq(archive,name)
            files.append({'path':name,'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()})
            groups=decode(data,r['width']);assert all(len(g)>=count for g in groups),(name,count,[len(g) for g in groups])
            # Some CL2 files contain surplus frames; the original table is authoritative.
            groups=[g[:count] for g in groups]
            anim.append((len(frames),count,max(1,r['rates'][st])))
            for d,group in enumerate(groups):
                for n,(height,rows) in enumerate(group):
                    # CL2 transparent runs and literal palette zero are different.
                    # Preserve every literal pixel, including original black edges.
                    pts=[(x,y) for y,row in enumerate(rows) for x,v in enumerate(row) if v>=0]
                    if pts:
                        x0=min(x for x,y in pts);y0=min(y for x,y in pts)
                        x1=max(x for x,y in pts)+1;y1=max(y for x,y in pts)+1
                    else:x0=y0=0;x1=y1=1
                    pixels=bytes(mapping[trn[rows[y][x]]] if rows[y][x]>=0 else 255 for y in range(y0,y1) for x in range(x0,x1))
                    feet=[(x,y) for x,y in pts if abs(x-r['width']//2)<=24 and y>=height//2 and max(pal[trn[rows[y][x]]*3:trn[rows[y][x]]*3+3])>=40]
                    if not feet:feet=pts or [(x0,y0)]
                    footy=max(y for x,y in feet)
                    footxs=[x for x,y in feet if y==footy]
                    footx=min(footxs,key=lambda x:abs(x-r['width']//2))
                    frames.append((len(bank),x1-x0,y1-y0,r['width']//2-x0,height-y0,footx-x0,footy-y0))
                    bank.extend(pixels)
                    if st==0 and n==0:
                        im=Image.frombytes('P',(x1-x0,y1-y0),pixels)
                        im.putpalette([c for rgb in colors for c in rgb])
                        mask=im.point(lambda v:0 if v==255 else 255,'L')
                        sheet.paste(im.convert('RGB'),(d*112+56-(r['width']//2-x0),t*126+112-(height-y0)),mask)
        animations.append(anim)
        draw.text((4,t*126+3),r['name'],fill='white')
    (ROOT/'monster-pixels.bin').write_bytes(bank)
    (ROOT/'monster-assets.png').write_bytes(b'')
    sheet.save(ROOT/'monster-assets.png')
    ai={'AI_ZOMBIE':0,'AI_SKELSD':1,'AI_FALLEN':2,'AI_SCAV':3}
    h=['/* Generated by build_monsters.py; original frame origins retained. */',
       'typedef struct { unsigned offset; u16 w,h; short ax,ay,footx,footy; } MonsterFrame;',
       'typedef struct { u16 first; u8 count,rate; } MonsterAnim;',
       'typedef struct { u8 ai,level,hpMin,hpMax,hit,hitFrame,damageMin,damageMax,armor; u16 xp; MonsterAnim anim[6]; } MonsterType;',
       'extern const u8 monsterPixels[];', 'static const MonsterFrame monsterFrames[]={']
    h += ['{%d,%d,%d,%d,%d,%d,%d},'%f for f in frames];h+=['};','static const MonsterType monsterTypes[]={']
    for r,an in zip(roster,animations):
        vals=[ai[r['ai']],r['level'],*r['hp'],r['hit'],r['attack_frame'],*r['damage'],r['armor'],r['xp']]
        h+=['{'+','.join(map(str,vals))+',{'+','.join('{%d,%d,%d}'%a for a in an)+'}},']
    h+=['};'];(ROOT/'monster_assets.h').write_text('\n'.join(h)+'\n')
    (ROOT/'monster_bank.s').write_text('.section .rodata\n.balign 4\n.global monsterPixels\nmonsterPixels:\n.incbin "monster-pixels.bin"\n')
    manifest=dict(roster=roster,frames=len(frames),pixels=len(bank),files=files,
        palette='Existing 168-color actor palette; InitMonsterTRN output-255-to-black normalization before nearest RGB remap',
        anchor='Original CL2 x=width/2, y=bottom edge; crop offsets never discarded',
        shadow='Every literal pixel retained; original black art plus contact ellipse',
        transparent_index=255,opaque_black_index=0,translation_rules=translation_rules)
    (ROOT/'monster-manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
    print(json.dumps({k:manifest[k] for k in ('frames','pixels')}))
    print('\n'.join(r['name'] for r in roster))

if __name__=='__main__':main()
