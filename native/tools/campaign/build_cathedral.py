"""Source-art cathedral trial. Geometry is an adaptation, not recovered mod code."""
from PIL import Image
import json,math

def build(R,images,grid,files,colors,add,fast):
 source=Image.new('P',(3072,1664),0);source.putpalette(files['town.pal'])
 for x,y in sorted(((x,y) for y in range(40) for x in range(40)),key=sum):
  im=images[grid[y][x]].resize((32,128),Image.Resampling.NEAREST)
  source.paste(im,(1536+(x-y)*16-16,(x+y)*8),im.point(lambda v:255 if v else 0,'1'))
 # Measured parallelograms in the original cathedral composite (1250,180 crop).
 quads=[(310,145,310,171,338,157,338,131), # tower masonry
        (383,197,365,211,401,192,419,178), # roof tiles, below the broken roof
        (316,177,316,204,336,194,336,167)] # red lancet window with stone surround
 patches=[]
 for quad in quads:
  xy=tuple(v for x,y in zip(quad[::2],quad[1::2]) for v in (1250+x,180+y))
  patches.append(source.transform((32,80),Image.Transform.QUAD,xy,Image.Resampling.NEAREST).convert('RGB'))
 strip=Image.new('RGB',(96,80));[strip.paste(im,(i*32,0)) for i,im in enumerate(patches)]
 quant=strip.quantize(colors=15,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE);qp=quant.getpalette()
 palette=[167]
 for i in range(len(quant.getcolors())):
  rgb=qp[i*3:i*3+3];idx=min(range(1,168),key=lambda j:sum((colors[j][k]-rgb[k])**2 for k in range(3)))
  if idx not in palette:palette.append(idx)
 materials=[]
 for im in patches:
  raw=bytes(min(range(len(palette)),key=lambda j:sum((colors[palette[j]][k]-rgb[k])**2 for k in range(3))) for rgb in im.getdata())
  packed=fast(bytes(raw[i]|raw[i+1]<<4 for i in range(0,2560,2)));materials.append((add(packed),len(packed)))
 faces=[]
 def face(points,mat=0,uv=None):
  if len(points)==3:points=points+[points[-1]]
  if uv is None:uv=[(0,80),(32,80),(32,0),(0,0)]
  # Native tile units -> cropped fixed point world; Y is already world height.
  vertices=[(round((x-8)*256),round(y),round((z-8)*256)) for x,y,z in points]
  faces.append((mat,vertices,uv))
 def wall(ax,az,bx,bz,h,mat=0,low=0):
  repeat=max(1,round(math.hypot(bx-ax,bz-az)*32)) if mat==0 else 32
  face([(ax,low,az),(bx,low,bz),(bx,h,bz),(ax,h,az)],mat,[(0,80),(repeat,80),(repeat,0),(0,0)])
 def solid(x,z):return 16<=x<=30 and 12<=z<=29 and grid[z][x] and files['town.sol'][grid[z][x]-1]&1
 # Preserve the actual SOL footprint. Merge collinear facade edges.
 groups={}
 for z in range(12,30):
  for x in range(16,31):
   if not solid(x,z):continue
   for side,(dx,dz) in enumerate([(-1,0),(1,0),(0,-1),(0,1)]):
    if solid(x+dx,z+dz):continue
    line=x+(side==1) if side<2 else z+(side==3);start=z if side<2 else x
    height=600 if z>=26 else 720
    groups.setdefault((side,line,height),[]).append(start)
 for (side,line,h),starts in groups.items():
  starts.sort();a=prev=starts[0]
  for n in starts[1:]+[999]:
   if n==prev+1:prev=n;continue
   if side<2:wall(line,a,line,prev+1,h)
   else:
    # The source stair tile is a solid-art edge, but its portal must be open visually.
    if line==29 and a<26.3 and prev+1>24.7:
     if a<24.7:wall(a,line,24.7,line,h)
     if prev+1>26.3:wall(26.3,line,prev+1,line,h)
    else:wall(a,line,prev+1,line,h)
   a=prev=n
 def roof(x0,z0,x1,z1,eave,rise):
  mid=(x0+x1)/2
  face([(x0,eave,z0),(mid,eave+rise,z0),(mid,eave+rise,z1),(x0,eave,z1)],1)
  face([(mid,eave+rise,z0),(x1,eave,z0),(x1,eave,z1),(mid,eave+rise,z1)],1)
  for z in [z0,z1]:face([(x0,eave,z),(x1,eave,z),(mid,eave+rise,z)],0)
 # Main nave and lower aisle: footprints measured against the source composite.
 roof(22,12,30,25,720,430)
 roof(18,19,22,26,600,260)
 # Tall square bell tower, with a four-sided pointed roof.
 tx0,tz0,tx1,tz1=18,16,22,20
 for ax,az,bx,bz in [(tx0,tz0,tx1,tz0),(tx1,tz0,tx1,tz1),(tx1,tz1,tx0,tz1),(tx0,tz1,tx0,tz0)]:
  wall(ax,az,bx,bz,1980)
  mx,mz=(ax+bx)/2,(az+bz)/2;dx,dz=(bx-ax)/8,(bz-az)/8
  # Nudge the overlay outward from the tower to prevent z-fighting.
  ox,oz=(mx-20)*0.006,(mz-18)*0.006
  for low in [920,1500]:wall(mx-dx+ox,mz-dz+oz,mx+dx+ox,mz+dz+oz,low+300,2,low)
 for a,b in [((tx0,tz0),(tx1,tz0)),((tx1,tz0),(tx1,tz1)),((tx1,tz1),(tx0,tz1)),((tx0,tz1),(tx0,tz0))]:face([(a[0],1980,a[1]),(b[0],1980,b[1]),(20,2380,18)],1)
 # Rounded entry roof and arched portal face the unchanged native (25,29) stair.
 cx,cz=25.5,26.5
 arc=[(cx+2.5*math.cos(i*math.pi/8),cz+2.5*math.sin(i*math.pi/8)) for i in range(9)]
 for a,b in zip(arc,arc[1:]):face([(a[0],600,a[1]),(b[0],600,b[1]),(cx,900,cz)],1)
 # Portal is a real open arch assembled from masonry; dark inset is behind it.
 center=25.5;front=29.0;half=.76;spring=325;rise=170
 wall(center-half,front-.02,center+half,front-.02,495,3)
 wall(center-1.12,front,center-half,front,600)
 wall(center+half,front,center+1.12,front,600)
 for i in range(8):
  a=math.pi-i*math.pi/8;b=math.pi-(i+1)*math.pi/8
  xa=center+half*math.cos(a);xb=center+half*math.cos(b)
  ya=spring+rise*math.sin(a);yb=spring+rise*math.sin(b)
  face([(xa,ya,front+.012),(xb,yb,front+.012),(xb,600,front+.012),(xa,600,front+.012)],0)
 # Source red windows along the nave's outer wall.
 for z in [15,19,23]:wall(30.01,z-.42,30.01,z+.42,550,2,230)
 h=['static const u8 cathedralPalette[]={'+','.join(map(str,palette))+'};','static const unsigned cathedralMaterials[][2]={'+','.join('{%d,%d}'%m for m in materials)+'};']
 h+=['static const short cathedralFaces[][22]={'+','.join('{'+','.join(map(str,[mat]+[a for v in verts for a in v]+[a for v in uv for a in v]+[0]))+'}' for mat,verts,uv in faces)+'};']
 report=dict(material_bytes=sum(n for _,n in materials),palette_colors=len(palette),faces=len(faces),native_entry=[25,29],tower=[tx0,tz0,tx1,tz1],reference='Drelvak cathedral entrance screenshot and original MPQ MIN/SOL composite',limitations=['Low-poly adaptation; manually estimated heights and roof volumes, not exact reconstruction.','Original broken roof details and sculpted buttresses are not reproduced.'])
 (R/'campaign/cathedral-geometry.json').write_text(json.dumps(report,indent=2)+'\n')
 return h
