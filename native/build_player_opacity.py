"""Restore literal black pixels from CL2; reserve 255 solely for transparent runs.
Keep existing nonblack colors and the v0.21 122x99 canvas/frame anchors unchanged.
"""
from pathlib import Path
import sys,re,json,hashlib
from build_monsters import decode,read_mpq,mpyq
ROOT=Path(__file__).resolve().parent
mpq=mpyq.MPQArchive(sys.argv[1],listfile=False)
text=(ROOT/'assets.h').read_text();updates={};audit=[]
for state,name,width in [('as','player',96),('aw','walk',96),('at','attack',128)]:
    path=fr'plrgfx\warrior\wls\wls{state}.cl2';raw=read_mpq(mpq,path)
    for direction,group in enumerate(decode(raw,width)):
        for frame,(height,rows) in enumerate(group):
            ident=f'{name}_{direction}_{frame}'
            old=list(map(int,re.search(r'\b'+ident+r'\[\]=\{([^}]+)',text)[1].split(',')))
            new=[255]*len(old);black=0;colored=0
            for y,row in enumerate(rows):
                for x,value in enumerate(row):
                    xx=x+61-width//2;yy=y+102-height
                    if value<0 or not(0<=xx<122 and 0<=yy<99):continue
                    at=yy*122+xx
                    if value==0:new[at]=0;black+=1
                    else:
                        assert old[at] not in (0,255),(ident,x,y,old[at])
                        new[at]=old[at];colored+=1
            updates[ident]=','.join(map(str,new))
            audit.append(dict(frame=ident,opaque_black=black,colored=colored))
def replace(m):
    ident=m[1]
    return 'static const u8 '+ident+'[]={'+updates[ident]+'};' if ident in updates else m[0]
text=re.sub(r'static const u8 (\w+)\[\]=\{[^}]+\};',replace,text)
(ROOT/'assets.h').write_text(text)
(ROOT/'player-opacity-manifest.json').write_text(json.dumps(dict(transparent_index=255,opaque_black_index=0,frames=audit),indent=2)+'\n')
print('Player opacity:',len(audit),'frames;',sum(a['opaque_black'] for a in audit),'literal black pixels restored')
