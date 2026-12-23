"""World-fixed thin stone walls from native SOL layout and CEL height cues.

Source images provide material and height; the hidden sides and 48-unit
thickness are a shoulder-view reconstruction, not original 3D geometry.
"""
def build(images,grid,selected,sol,lut,add,compress):
 cells={}
 for positions,kind in selected:
  if kind!=3:continue
  for x,z in positions:
   n=grid[z+8][x+8]
   if n and sol[n-1]&1:
    # A 64x32 diamond spans two half-axes. Its ground edge projects
    # 32 px horizontally at 45 degrees. At 30 degrees elevation the
    # vertical scale is 256 / (32 * sqrt(2) * cos(30 deg)) ~= 6.53.
    # Retain the four-pixel minimum for crumbled sections.
    rise=max(4,224-images[n].getbbox()[1])
    cells[x,79-z]=(rise*653+50)//100
 faces=[];bounds=[];segments=[];ranges=[]
 def emit(points,top=False,u=32):
  uv=[0,0,u,0,u,79,0,79] if top else [0,79,u,79,u,0,0,0]
  faces.append([int(top)]+[v for p in points for v in p]+uv+[0])
  bounds.append([min(p[0]for p in points),min(p[2]for p in points),max(p[0]for p in points),max(p[2]for p in points)])
 for (x,z),h in sorted(cells.items()):
  nx=any((x+d,z)in cells for d in (-1,1));nz=any((x,z+d)in cells for d in (-1,1))
  axes=([0]if nx else [])+([1]if nz else []) or [0]
  for axis in axes:
   dx,dz=(1,0)if axis==0 else(0,1)
   prev=cells.get((x-dx,z-dz));nxt=cells.get((x+dx,z+dz))
   ha=(h+prev)//2 if prev else max(12,h*3//4)
   hb=(h+nxt)//2 if nxt else max(12,h*3//4)
   x0=x*256+(104 if axis else 0);x1=x*256+(152 if axis else 256)
   z0=z*256+(0 if axis else 104);z1=z*256+(256 if axis else 152)
   if len(axes)==2:
    if axis==0:
     if prev is None:x0=x*256+104
     if nxt is None:x1=x*256+152
    else:
     if prev is None:z0=z*256+104
     if nxt is None:z1=z*256+152
   first=len(faces)
   heights=[ha,hb,hb,ha]if axis==0 else[ha,ha,hb,hb]
   p=[(x0,heights[0],z0),(x1,heights[1],z0),(x1,heights[2],z1),(x0,heights[3],z1)]
   for side,(a,b)in enumerate([(0,1),(1,2),(2,3),(3,0)]):
    if (axis==0 and ((side==3 and prev is not None)or(side==1 and nxt is not None)))or(axis==1 and((side==0 and prev is not None)or(side==2 and nxt is not None))):continue
    aa,bb=p[a],p[b];u=max(1,(abs(bb[0]-aa[0])+abs(bb[2]-aa[2]))//8)
    emit([(aa[0],0,aa[2]),(bb[0],0,bb[2]),bb,aa],u=u)
   emit(p,True,u=max(1,(x1-x0 if axis==0 else z1-z0)//8))
   segments.append([x,z,axis,x0,z0,x1,z1,ha,hb])
   ranges.append([x0,z0,x1,z1,first,len(faces)])
 materials=[]
 for top in (False,True):
  samples=[images[1056].getpixel((32+x,(205 if top else 211)+x//2+y*(5 if top else 13)//80))for y in range(80)for x in range(32)]
  raw=bytes(lut[v]for v in samples);data=compress(raw);materials.append((add(data),len(data)))
 def rows(name,typ,values,w):return 'static const '+typ+' '+name+'[]['+str(w)+']={'+','.join('{'+','.join(map(str,row))+'}'for row in values)+'};'
 header=[rows('townChurchyardFaces','short',faces,22),rows('townChurchyardBounds','short',bounds,4),rows('townChurchyardMaterials','unsigned',materials,2),rows('townChurchyardSegments','short',segments,9),rows('townChurchyardRanges','short',ranges,6)]
 return header,dict(cells=len(cells),segments=len(segments),faces=len(faces),thickness=48,height_range=[min(cells.values()),max(cells.values())],material_source_piece=1056,geometry='world-fixed narrow wall strips; source SOL layout and CEL height cues; reconstructed hidden sides')
