"""Original Rogue bow, Sorcerer staff/fire cast and directional missile art.
Generated pixels use the v0.25 palette: opaque black 0, transparent runs 255.
"""
from pathlib import Path
import argparse,hashlib,json,re,struct
from PIL import Image,ImageDraw
from build_monsters import decode,read_mpq,mpyq
from sorcerer_palette import cloth_edge_lut,render_palette_rows
ROOT=Path(__file__).resolve().parent

def single(raw,width):
    # Missile CL2 files contain one frame table, without the eight-direction table.
    return decode(struct.pack('<8I',*([32]*8))+raw,width)[0]

def main():
    ap=argparse.ArgumentParser();ap.add_argument('mpq');args=ap.parse_args()
    archive=mpyq.MPQArchive(args.mpq,listfile=False)
    pal=read_mpq(archive,r'Levels\L1Data\L1_1.PAL')
    values=list(map(int,re.search(r'palette\[.*?\]\s*=\s*\{([^}]+)',(ROOT/'assets.h').read_text())[1].split(',')))
    colors=[tuple(((v>>shift)&31)*255//31 for shift in (0,5,10)) for v in values]
    lut=[min(range(len(colors)),key=lambda j:sum((colors[j][k]-pal[i*3+k])**2 for k in range(3))) for i in range(256)]
    lut[0]=0
    cloth,corrected=cloth_edge_lut(pal,colors)
    planted_feet={p['name']:p['box'] for p in json.loads(
        (ROOT/'idle-feet-patches.json').read_text())['patches'] if p['bank']=='ranged'}
    bank=bytearray();frames=[];bounds=[];files=[];audit=[];clips=[];rogue_canvas=None;sorcerer_canvas=None
    def get(path):
        raw=read_mpq(archive,path)
        files.append(dict(path=path,bytes=len(raw),sha256=hashlib.sha256(raw).hexdigest()))
        return raw
    def add(rows,width,height,anchor,ident,canvas=None):
        pts=[(x,y) for y,row in enumerate(rows) for x,v in enumerate(row) if v>=0]
        assert pts,ident
        x0=min(p[0] for p in pts);x1=max(p[0] for p in pts)+1
        y0=min(p[1] for p in pts);y1=max(p[1] for p in pts)+1
        if canvas is not None:
            # A shared source-space canvas keeps scale/sample phase identical
            # across poses. Per-frame cropping caused extra one-pixel foot bob.
            x0=width//2+canvas[0];x1=width//2+canvas[2]
            y0=height-6+canvas[1];y1=height-6+canvas[3]
        w,h=x1-x0,y1-y0
        if ident.startswith('SLT'):
            mapped=render_palette_rows(rows,lut,cloth,corrected)
            if ident in planted_feet:
                # Preserve the bank pixels used by the idle foot-alignment patch.
                fx0,fy0,fx1,fy1=planted_feet[ident]
                for y in range(y0+fy0,y0+fy1):
                    for x in range(x0+fx0,x0+fx1):
                        v=rows[y][x] if 0<=y<height and 0<=x<width else -1
                        if v>=0:mapped[y][x]=lut[v]
        else:
            mapped=[[lut[v] if v>=0 else -1 for v in row] for row in rows]
        pixels=bytes(mapped[y][x] if 0<=y<height and 0<=x<width and mapped[y][x]>=0 else 255
                     for y in range(y0,y1) for x in range(x0,x1))
        bstart=len(bounds)
        for y in range(h):
            xs=[x for x in range(w) if pixels[y*w+x]!=255]
            a,b=(min(xs),max(xs)+1) if xs else (0,0);bounds.append(a|(b<<8))
        feet=[(x,y) for x,y in pts if abs(x-width//2)<=24 and y>=height//2 and max(pal[rows[y][x]*3:rows[y][x]*3+3])>=40]
        if not feet:feet=pts
        footy=max(y for x,y in feet);footx=min((x for x,y in feet if y==footy),key=lambda x:abs(x-width//2))
        # Player canvas in v0.25 uses CL2 bottom minus six source pixels.
        # Effects are centered on their flight-height point, as in the GBA adapter.
        ax,ay=(width//2,height-6) if anchor=='hero' else ((x0+x1)//2,(y0+y1)//2)
        frames.append((len(bank),bstart,w,h,ax-x0,ay-y0,footx-x0,footy-y0))
        bank.extend(pixels)
        assert sum(v!=255 for v in pixels)==len(pts)
        audit.append(dict(name=ident,w=w,h=h,source_opaque=len(pts),opaque_black=pixels.count(0),transparent=pixels.count(255)))
    for folder,prefix,actions in [('Rogue','RLB',[('AS',96,8),('AW',96,8),('AT',128,12)]),('Sorceror','SLT',[('AS',96,8),('AW',96,8),('FM',128,12)])]:
        row=[];decoded=[];canvas=None
        for state,width,count in actions:
            raw=get(fr'PlrGFX\{folder}\{prefix}\{prefix}{state}.CL2');groups=decode(raw,width)
            assert len(groups)==8 and all(len(g)==count for g in groups)
            decoded.append((state,width,count,groups))
        if prefix in ('RLB','SLT'):
            extents=[]
            for state,width,count,groups in decoded:
                for group in groups:
                    for height,rows in group:
                        pts=[(x-width//2,y-(height-6)) for y,row_pixels in enumerate(rows) for x,v in enumerate(row_pixels) if v>=0]
                        extents.append((min(x for x,y in pts),min(y for x,y in pts),max(x for x,y in pts)+1,max(y for x,y in pts)+1))
            canvas=(min(e[0] for e in extents),min(e[1] for e in extents),max(e[2] for e in extents),max(e[3] for e in extents))
            if prefix=='RLB':rogue_canvas=canvas
            else:sorcerer_canvas=canvas
        for state,width,count,groups in decoded:
            row.append((len(frames),count))
            for d,group in enumerate(groups):
                for n,(height,rows) in enumerate(group):add(rows,width,height,'hero',f'{prefix}{state}-d{d}-f{n}',canvas)
        clips.append(row)
    arrow_first=len(frames)
    group=single(get(r'Missiles\Arrows.CL2'),96);assert len(group)==16
    for d,(height,rows) in enumerate(group):add(rows,96,height,'effect',f'arrow-d{d}')
    fire_first=len(frames)
    for d in range(16):
        group=single(get(fr'Missiles\Fireba{d+1}.CL2'),96);assert len(group)==14
        for n,(height,rows) in enumerate(group):add(rows,96,height,'effect',f'firebolt-d{d}-f{n}')
    impact_first=len(frames)
    group=single(get(r'Missiles\MagBlos.CL2'),128);assert len(group)==10
    for n,(height,rows) in enumerate(group):add(rows,128,height,'effect',f'fire-impact-f{n}')
    staff_first=len(frames)
    staff=decode(get(r'PlrGFX\Sorceror\SLT\SLTAT.CL2'),128)
    assert all(len(group)==16 for group in staff)
    for d,group in enumerate(staff):
        for n,(height,rows) in enumerate(group):
            add(rows,128,height,'hero',f'SLTAT-d{d}-f{n}')
    (ROOT/'ranged-pixels.bin').write_bytes(bank)
    out=['/* Generated from original MPQ by build_ranged_assets.py. */',
      'typedef struct {unsigned offset,bounds;u16 w,h;short ax,ay,footx,footy;} RangedFrame;',
      'typedef struct {u16 first;u8 count;} HeroClip;',
      'extern const u8 rangedPixels[];',
      'static const RangedFrame rangedFrames[]={']
    out+=['{'+','.join(map(str,f))+'},' for f in frames]
    out+=['};','static const HeroClip heroClips[2][3]={'+','.join('{'+','.join('{%d,%d}'%v for v in row)+'}' for row in clips)+'};',
      f'static const HeroClip sorcererStaffClip={{{staff_first},16}};',
      'static const u16 rangedBounds[]={'+','.join(map(str,bounds))+'};',
      f'#define RANGED_FRAME_COUNT {len(frames)}',f'#define ARROW_FIRST {arrow_first}',f'#define FIRE_FIRST {fire_first}',f'#define IMPACT_FIRST {impact_first}']
    (ROOT/'ranged_assets.h').write_text('\n'.join(out)+'\n')
    manifest=dict(files=files,hero_frames=arrow_first,total_frames=len(frames),bank_bytes=len(bank),bank_sha256=hashlib.sha256(bank).hexdigest(),clips=clips,staff_clip=[staff_first,16],
      transparent_index=255,opaque_black_index=0,rogue_canvas=rogue_canvas,sorcerer_canvas=sorcerer_canvas,source_palette_sha256=hashlib.sha256(pal).hexdigest(),frames=audit,
      source_revision='bangooh/diablo-gba b098dfb3c3cbe05e76b55c3446d42dcf1637156e: original/player.cpp + original/misdat.cpp; full native frames retained')
    (ROOT/'ranged-assets-manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
    sheet=Image.new('RGB',(8*128,2*150),(24,24,30));draw=ImageDraw.Draw(sheet)
    for c in range(2):
        clip=clips[c][0]
        for d in range(8):
            off,_,w,h,ax,ay,*_=frames[clip[0]+d*clip[1]]
            im=Image.frombytes('P',(w,h),bytes(bank[off:off+w*h]));im.putpalette([v for color in colors for v in color]+[0]*(768-3*len(colors)))
            sheet.paste(im.convert('RGB'),(d*128+64-ax,c*150+135-ay),im.point(lambda v:0 if v==255 else 255,'L'))
        draw.text((5,c*150+5),['ROGUE / BOW','SORCERER / STAFF'][c],fill='white')
    sheet.save(ROOT/'ranged-classes.png')
    print(json.dumps({k:manifest[k] for k in ['hero_frames','total_frames','bank_bytes','bank_sha256']}))

if __name__=='__main__':main()
