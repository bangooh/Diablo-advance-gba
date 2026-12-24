"""Locate the planted boot in each existing player frame without moving sprites."""
from pathlib import Path
import re,json
ROOT=Path(__file__).resolve().parent
text=(ROOT/'assets.h').read_text()
palette=list(map(int,re.search(r'palette\[.*?\]\s*=\s*\{([^}]+)',text)[1].split(',')))
rgb=[(v&31,(v>>5)&31,(v>>10)&31) for v in palette]
images=dict(re.findall(r'static const u8 (\w+)\[\]=\{([^}]+)',text))
out=['/* Frame-specific planted-foot contact; player ground anchor stays fixed. */',
     'typedef struct {u8 x,y;} FootContact;']
audit=[]
for name in ('player','walk','attack'):
    table=re.search(r'static const Sprite '+name+r'\[\]=\{(.*?)\};',text)[1]
    contacts=[]
    for sw,sh,ident,ground in re.findall(r'\{(\d+),(\d+),(\w+),(\d+)\}',table):
        w,h=int(sw),int(sh)
        data=list(map(int,images[ident].split(',')))
        boots=[]
        for y in range(h*3//5,h):
            for x in range(w//2-30,w//2+31):
                if data[y*w+x]==255:continue
                r,g,b=rgb[data[y*w+x]]
                if r>=6 and r*5>g*6 and r*5>b*6:boots.append((x,y))
        assert boots,ident
        bottom=max(y for x,y in boots)
        xs=[x for x,y in boots if y==bottom]
        cx=min(xs,key=lambda x:abs(x-w//2))
        contacts.append((cx,bottom))
        audit.append(dict(frame=ident,x=cx,y=bottom,old_ground=int(ground),gap_source_pixels=int(ground)-bottom-1))
    out+=['static const FootContact '+name+'Feet[]={'+','.join('{%d,%d}'%p for p in contacts)+'};']
(ROOT/'foot_contacts.h').write_text('\n'.join(out)+'\n')
(ROOT/'foot-contact-manifest.json').write_text(json.dumps(audit,indent=2)+'\n')
print('Player contacts:',len(audit),'old gaps:',min(a['gap_source_pixels'] for a in audit),max(a['gap_source_pixels'] for a in audit))
