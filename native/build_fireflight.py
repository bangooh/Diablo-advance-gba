"""Split native fire art into a rounded head and a masked trailing surface.
All colors and all 16 directions / 14 animation poses come from the existing
MPQ conversion. No procedural flame or replacement art is introduced.
"""
from pathlib import Path
import hashlib,json,math,re,struct
from PIL import Image,ImageDraw,ImageFont
R=Path(__file__).resolve().parent
(R/'build').mkdir(exist_ok=True)
s=(R/'ranged_assets.h').read_text();start=int(re.search(r'#define FIRE_FIRST (\d+)',s)[1]);end=int(re.search(r'#define IMPACT_FIRST (\d+)',s)[1]);assert end-start==224
entries=[tuple(map(int,m.split(','))) for m in re.findall(r'\{([\d,]+)\}',s)][:end]
source=(R/'ranged-pixels.bin').read_bytes();pal=list(map(int,re.search(r'palette\[.*?\]\s*=\s*\{([^}]+)',(R/'assets.h').read_text())[1].split(',')))
rgb=[tuple(((c>>sh)&31)*255//31 for sh in (0,5,10)) for c in pal];lum=[(c[0]*3+c[1]*6+c[2])/10 for c in rgb]
bank=bytearray();bounds=[];frames=[];records=[]
for index in range(start,end):
 off,_,w,h,ax,ay,*_=entries[index];raw=source[off:off+w*h];pts=[(x,y,v) for y in range(h) for x in range(w) if (v:=raw[y*w+x])!=255]
 peak=max(lum[v] for x,y,v in pts);bright=[(x,y,max(1,lum[v]-peak*.65)**2) for x,y,v in pts if lum[v]>=peak*.72]
 weight=sum(v for x,y,v in bright);cx=sum((x+.5)*v for x,y,v in bright)/weight;cy=sum((y+.5)*v for x,y,v in bright)/weight
 radius=max(math.hypot(x+.5-cx,y+.5-cy) for x,y,v in bright)+2
 far=sorted(pts,key=lambda p:(p[0]+.5-cx)**2+(p[1]+.5-cy)**2,reverse=True)[:max(4,len(pts)//4)]
 bx=sum(x+.5-cx for x,y,v in far);by=sum(y+.5-cy for x,y,v in far);length=math.hypot(bx,by);assert length>0
 bx/=length;by/=length
 head=bytearray([255])*(w*h);tail=bytearray([255])*(w*h)
 for x,y,v in pts:
  along=(x+.5-cx)*bx+(y+.5-cy)*by
  if along<=radius:head[y*w+x]=v
  if along>=0:tail[y*w+x]=v
 # Keep every native colored pixel in at least one surface, with overlap at attachment.
 assert all(v==255 or head[i]==v or tail[i]==v for i,v in enumerate(raw))
 hp=[(x,y) for y in range(h) for x in range(w) if head[y*w+x]!=255];x0=min(x for x,y in hp);x1=max(x for x,y in hp)+1;y0=min(y for x,y in hp);y1=max(y for x,y in hp)+1
 x0=0;x1=w;y0=0;y1=h
 hw=x1-x0;hh=y1-y0;head_crop=b''.join(head[y*w+x0:y*w+x1] for y in range(y0,y1));head_off=len(bank);bank.extend(head_crop);tail_off=len(bank);bank.extend(tail);bound_off=len(bounds)
 for y in range(hh):
  xs=[x for x in range(hw) if head_crop[y*hw+x]!=255];bounds.append(min(xs)|((max(xs)+1)<<8) if xs else 0)
 frames.append((head_off,tail_off,bound_off,w,h,hw,hh,round(cx*256),round(cy*256),round(bx*256),round(by*256),ax*256,ay*256))
 records.append(dict(frame=index,direction=(index-start)//14,pose=(index-start)%14,center=[cx,cy],back_axis=[bx,by],head_radius=radius,source_opaque=len(pts),head_opaque=sum(v!=255 for v in head_crop),tail_opaque=sum(v!=255 for v in tail)))
(R/'fireflight-pixels.bin').write_bytes(bank);digest=hashlib.sha256(bank).hexdigest()
(R/'fireflight_bank.s').write_text('@ Pixel SHA256: '+digest+'\n.section .rodata\n.balign 4\n.global fireFlightPixels\nfireFlightPixels:\n.incbin "fireflight-pixels.bin"\n')
header=['/* Native masked fire heads and trails, all 16 directions / 14 poses. */','typedef struct {unsigned head,tail,bounds;u8 w,h,hw,hh;short cx,cy,bx,by,hax,hay;} FireFlightFrame;','extern const u8 fireFlightPixels[];','static const FireFlightFrame fireFlightFrames[]={']
header+=['{'+','.join(map(str,f))+'},' for f in frames];header+=['};','static const u16 fireFlightBounds[]={'+','.join(map(str,bounds))+'};']
(R/'fireflight_assets.h').write_text('\n'.join(header)+'\n')
manifest=dict(source_sha256=hashlib.sha256(source).hexdigest(),bytes=len(bank),sha256=digest,frames=records,method='Brightness-weighted native head center. Original pixels split into overlapping head/tail masks. Tail backward axis from farthest quartile of native opaque pixels. Head billboards; tail follows elevated world flight plane.')
(R/'fireflight-manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
sheet=Image.new('RGB',(16*84,160),(24,24,30));draw=ImageDraw.Draw(sheet)
for direction in range(16):
 idx=start+direction*14+5;off,_,w,h,*_=entries[idx];im=Image.frombytes('P',(w,h),source[off:off+w*h]);im.putpalette([v for c in rgb for v in c]+[0]*(768-3*len(rgb)));mask=im.point(lambda v:0 if v==255 else 255,'L');x=direction*84+(84-w*2)//2;y=26
 sheet.paste(im.convert('RGB').resize((w*2,h*2),Image.Resampling.NEAREST),(x,y),mask.resize((w*2,h*2),Image.Resampling.NEAREST));rec=records[idx-start];cx,cy=rec['center'];rr=rec['head_radius']
 draw.ellipse((x+2*(cx-rr),y+2*(cy-rr),x+2*(cx+rr),y+2*(cy+rr)),outline=(40,230,230));draw.text((direction*84+6,5),f'dir {direction}',fill='white')
sheet.save(R/'build/fireflight-anchors.png');print('Fire flight masks:',len(frames),'frames,',len(bank),'bytes; native pixels retained')
