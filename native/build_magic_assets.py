"""Native MPQ spell frames, lossless empty-row trimming; palette index 0 is opaque."""
from pathlib import Path
import sys,re,struct,json,hashlib
from build_monsters import decode,read_mpq,mpyq
from sorcerer_palette import cloth_edge_lut,render_palette_rows
R=Path(__file__).resolve().parent
a=mpyq.MPQArchive(sys.argv[1],listfile=False)
pal=read_mpq(a,r'Levels\L1Data\L1_1.PAL')
vals=list(map(int,re.search(r'palette\[.*?\]\s*=\s*\{([^}]+)',(R/'assets.h').read_text())[1].split(',')))[:168]
colors=[tuple(((v>>s)&31)*255//31 for s in (0,5,10)) for v in vals]
lut=[min(range(168),key=lambda j:sum((colors[j][k]-pal[i*3+k])**2 for k in range(3))) for i in range(256)];lut[0]=0
cloth,corrected=cloth_edge_lut(pal,colors)
bank=bytearray();rowspec=[];frames=[];clips=[];sources=[];counts={}
def get(path):
 raw=read_mpq(a,path);sources.append(dict(path=path,bytes=len(raw),sha256=hashlib.sha256(raw).hexdigest()));return raw
def add_clip(name,groups,width,anchor='ground',count=None):
 first=len(frames)
 if count:groups=[g[:count] for g in groups]
 n=len(groups[0]);assert all(len(g)==n for g in groups)
 # Shared native canvas across every direction and pose prevents per-frame resampling jitter.
 pts=[]
 for g in groups:
  for h,rr in g:
   pts.extend((x-width//2,y-h+(6 if anchor=='hero' else 0)) for y,row in enumerate(rr) for x,v in enumerate(row) if v>=0)
 x0=min(x for x,y in pts);x1=max(x for x,y in pts)+1;y0=min(y for x,y in pts);y1=max(y for x,y in pts)+1
 w=x1-x0;hh=y1-y0;assert w<256 and hh<256,(name,w,hh)
 for g in groups:
  for h,rr in g:
   start=len(rowspec);off=len(bank);opaque=0;black=0
   if name.startswith('SLT'):
    mapped=render_palette_rows(rr,lut,cloth,corrected,casting=name!='SLTFM')
   else:
    mapped=[[lut[v] if v>=0 else -1 for v in row] for row in rr]
   for yy in range(y0,y1):
    y=yy+h-(6 if anchor=='hero' else 0)
    row=[mapped[y][x+width//2] if 0<=y<h and 0<=x+width//2<width and mapped[y][x+width//2]>=0 else 255 for x in range(x0,x1)]
    xx=[i for i,v in enumerate(row) if v!=255];lo=min(xx) if xx else 0;hi=max(xx)+1 if xx else 0
    rowspec.append((len(bank),lo|(hi<<8)));bank.extend(row[lo:hi]);opaque+=sum(v!=255 for v in row);black+=row.count(0)
   ax=-x0;ay=-y0
   if anchor=='center':ax=w//2;ay=hh//2
   frames.append((start,w,hh,ax,ay))
   counts[name]=counts.get(name,0)+opaque
 clips.append((name,first,n,len(groups)))
def missile(name,width,files=1,count=None,anchor='ground'):
 groups=[]
 for i in range(files):
  raw=get('Missiles\\'+name+(str(i+1) if files>1 else '')+'.CL2')
  groups.append(decode(struct.pack('<8I',*([32]*8))+raw,width)[0])
 add_clip(name,groups,width,anchor,count)
for name,w,c in [('Lghning',96,8),('Firewal1',128,13),('Firewal2',128,11),('Guard1',96,15),('Guard2',96,14),('Guard3',96,3),('Portal1',96,16),('Portal2',96,16),('Bluexfr',160,19),('Bluexbk',160,19),('Manashld',96,1),('Inferno',96,20),('Miniltng',64,8),('Newexp',96,15),('Bigexp',160,15),('Ressur1',96,16),('Flare',128,16),('Flareexp',128,7),('Holyexpl',160,8),('Sklball9',96,8)]:
 missile(name,w,count=c,anchor='center' if name in ('Flare','Flareexp','Sklball9') else 'ground')
missile('Holy',96,16,14,'center');missile('Sklball',96,8,16,'center');missile('Firerun',96,8,12)
for name,count in [('GolemW',16),('GolemA',12)]:add_clip(name,decode(get('Monsters\\Golem\\'+name+'.CL2'),96),96,count=count)
# Use the native elemental casting poses, with a fixed full-clip ground anchor.
for folder,prefix,width in [('Warrior','WLS',96),('Rogue','RLB',96),('Sorceror','SLT',128)]:
 for action in ['FM','LM','QM']:
  name=prefix+action;add_clip(name,decode(get('PlrGFX\\'+folder+'\\'+prefix+'\\'+name+'.CL2'),width),width,'hero')
# Append the original Betrayer portal without renumbering existing spell art.
missile('Rportal2',96,count=16)
h=['/* Generated from native MPQ. Row trimming is lossless. */','typedef struct {unsigned offset;u16 bounds;} MagicRow;','typedef struct {unsigned row;u8 w,h;short ax,ay;} MagicFrame;','typedef struct {u16 first;u8 count,dirs;} MagicClip;','extern const u8 magicPixels[];','static const MagicRow magicRows[]={']
h+=['{%d,%d},'%v for v in rowspec];h+=['};','static const MagicFrame magicFrames[]={']
h+=['{%d,%d,%d,%d,%d},'%v for v in frames];h+=['};','static const MagicClip magicClips[]={']
h+=['{%d,%d,%d},'%v[1:] for v in clips];h+=['};']
h+=['#define ART_'+v[0].upper()+' '+str(i) for i,v in enumerate(clips)]
(R/'magic_assets.h').write_text('\n'.join(h)+'\n');(R/'magic-pixels.bin').write_bytes(bank)
(R/'magic_bank.s').write_text('@ SHA256 '+hashlib.sha256(bank).hexdigest()+'\n.section .rodata\n.balign 4\n.global magicPixels\nmagicPixels:\n.incbin "magic-pixels.bin"\n')
(R/'magic-manifest.json').write_text(json.dumps(dict(sources=sources,clips=clips,frames=len(frames),rows=len(rowspec),bytes=len(bank),sha256=hashlib.sha256(bank).hexdigest(),opaque_pixels=counts,transparency=255,opaque_black=0),indent=2)+'\n')
print('Native magic:',len(frames),'frames,',len(bank),'pixel bytes,',len(rowspec),'trimmed rows')
