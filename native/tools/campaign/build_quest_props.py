"""Original quest objects: closed/open endpoint frames and stable source anchors."""
from pathlib import Path
import sys,struct,re,json,hashlib
R=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(R),str(R/'tools')]
from build_lamp_flames import decode
from mpq_read import read_mpq
import mpyq
arc=mpyq.MPQArchive(sys.argv[1],listfile=False)
pal=(R/'L1.PAL').read_bytes();values=map(int,re.search(r'palette\[.*?=\s*\{([^}]+)',(R/'assets.h').read_text())[1].split(','))
colors=[tuple((v>>k&31)*255//31 for k in (0,5,10)) for v in values]
lut=[min(range(168),key=lambda j:sum((colors[j][k]-pal[3*i+k])**2 for k in range(3))) for i in range(256)]
pixels=[];spec=[];report=[]
for name in ('Book2','Lever','CruxSk1','CruxSk2','CruxSk3','Mcirl','Altboy','LzStand','Mushptch'):
 width=128 if name in ('Altboy','LzStand') else 96
 path='Objects\\'+name+'.CEL';raw=read_mpq(arc,path);count=struct.unpack_from('<I',raw)[0]
 numbers=(1,count);frames=[decode(raw,f,width) for f in numbers]
 coords=[(x,y) for a in frames for y,row in enumerate(a) for x,v in enumerate(row) if v>=0]
 x0=min(x for x,y in coords);x1=max(x for x,y in coords)+1;y0=min(y for x,y in coords);y1=max(y for x,y in coords)+1
 for a in frames:
  spec.append((len(pixels),x1-x0,y1-y0,width//2-x0,len(a)-y0))
  pixels.extend(255 if v<0 else lut[v] for row in a[y0:y1] for v in row[x0:x1])
 report.append(dict(source=path,sha256=hashlib.sha256(raw).hexdigest(),source_frames=count,stored_frames=numbers,crop=[x0,y0,x1,y1]))
h=['/* Original CEL endpoint frames with stable canvas anchors. */','typedef struct {unsigned offset;u16 w,h;short ax,ay;} QuestPropFrame;',
 'static const QuestPropFrame questPropFrames[]={'+','.join('{'+','.join(map(str,r))+'}' for r in spec)+'};',
 'static const u8 questPropPixels[]={'+','.join(map(str,pixels))+'};']
(R/'campaign/quest_props.h').write_text('\n'.join(h)+'\n');(R/'campaign/quest-props.json').write_text(json.dumps(report,indent=2)+'\n')
print('Original quest object endpoint pixels',len(pixels))
