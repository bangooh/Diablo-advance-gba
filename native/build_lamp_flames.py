"""Pack the supplied Cathedral L1Braz CEL, preserving all 26 flame frames."""
from pathlib import Path
import argparse,struct,re,hashlib,json
from build_monsters import read_mpq,mpyq
R=Path(__file__).resolve().parent

def decode(data,frame,width):
 a,b=struct.unpack_from('<II',data,4*frame);s=data[a:b];i=struct.unpack_from('<H',s)[0];p=[]
 while i<len(s):
  n=s[i];i+=1
  if n>=128:p.extend([-1]*(256-n))
  else:p.extend(s[i:i+n]);i+=n
 assert len(p)%width==0
 return [p[y:y+width] for y in range(len(p)-width,-1,-width)]

def main():
 ap=argparse.ArgumentParser();ap.add_argument('mpq',nargs='?');args=ap.parse_args()
 source=R/'reference/L1Braz.CEL'
 if args.mpq:
  archive=mpyq.MPQArchive(args.mpq,listfile=False)
  source.write_bytes(read_mpq(archive,r'Objects\L1Braz.CEL'))
 data=source.read_bytes();count=struct.unpack_from('<I',data)[0];assert count==26
 frames=[decode(data,f,64) for f in range(1,count+1)]
 coords=[(x,y) for a in frames for y,row in enumerate(a) for x,v in enumerate(row) if v>=0]
 x0=min(x for x,y in coords);x1=max(x for x,y in coords)+1
 y0=min(y for x,y in coords);y1=max(y for x,y in coords)+1
 pal=(R/'L1.PAL').read_bytes();raw=re.search(r'palette\[.*?=\s*\{([^}]+)',(R/'assets.h').read_text())[1]
 colors=[tuple(((v>>k)&31)*255//31 for k in (0,5,10)) for v in map(int,raw.split(','))]
 mapping=[min(range(168),key=lambda j:sum((colors[j][k]-pal[3*i+k])**2 for k in range(3))) for i in range(256)]
 pixels=bytes(255 if v<0 else mapping[v] for a in frames for row in a[y0:y1] for v in row[x0:x1])
 lines=['/* Original Objects/L1Braz.CEL: fixed canvas anchor, 26 native frames. */',
 f'#define LAMP_FLAME_FRAMES {count}',f'#define LAMP_FLAME_WIDTH {x1-x0}',f'#define LAMP_FLAME_HEIGHT {y1-y0}',f'#define LAMP_FLAME_ANCHOR_X {32-x0}',
 f'static const u8 lampFlamePixels[{len(pixels)}]={{'+','.join(map(str,pixels))+'};']
 (R/'lamp_flames.h').write_text('\n'.join(lines)+'\n')
 (R/'lamp-flames-manifest.json').write_text(json.dumps(dict(source=r'Objects\L1Braz.CEL',sha256=hashlib.sha256(data).hexdigest(),frames=count,source_width=64,crop=[x0,y0,x1,y1],transparent=255),indent=2)+'\n')
 print('L1Braz packed',count,'frames',x1-x0,y1-y0,len(pixels),'bytes')
if __name__=='__main__':main()
