"""Deterministic half-rock thinning with a source-coordinate route to Wirt."""
import heapq

def select(groups,grid,building_ids,sol):
 rocks=[(i,p)for i,(p,k)in enumerate(groups)if k==1]
 # The Wirt shore boulder includes water piece 279. Removing its drawing
 # cannot remove the river. Keep this whole source composite visible.
 protected={i for i,p in rocks if any(grid[z+8][x+8]==279 for x,z in p)}
 owners={q:i for i,p in rocks if i not in protected for q in p}
 obstacles={q for p,k in groups if k!=1 for q in p if sol[grid[q[1]+8][q[0]+8]-1]&1}
 start=(67,60);goal=(3,45);dist={start:0};parent={};heap=[(0,start)]
 while heap:
  cost,p=heapq.heappop(heap)
  if cost!=dist[p]:continue
  if p==goal:break
  for dx,dz in ((1,0),(-1,0),(0,1),(0,-1)):
   q=(p[0]+dx,p[1]+dz);x,z=q
   if not(2<=x<76 and 2<=z<76)or q in obstacles:continue
   n=grid[z+8][x+8]
   if not n or (sol[n-1]&1 and q not in owners):continue
   nc=cost+(12 if q in owners else 1)
   if nc<dist.get(q,10**9):dist[q]=nc;parent[q]=p;heapq.heappush(heap,(nc,q))
 assert goal in dist,'Wirt route requires reviewing a non-rock obstacle'
 path=[goal]
 while path[-1]!=start:path.append(parent[path[-1]])
 corridor={(x+dx,z+dz)for x,z in path for dx,dz in ((0,0),(1,0),(-1,0),(0,1),(0,-1))}
 remove={owners[q]for q in corridor if q in owners};target=len(rocks)//2
 assert len(remove)<=target
 # Even spatial distribution, with rocks near the Wirt route removed first.
 remaining=[i for i,p in rocks if i not in remove and i not in protected]
 need=target-len(remove)
 for k in range(need):remove.add(remaining[k*len(remaining)//need])
 released=sorted({(79-z)*80+x for i,p in rocks if i in remove for x,z in p})
 return [(p,k)for i,(p,k)in enumerate(groups)if i not in remove],released,path,dict(rocks_before=len(rocks),rocks_after=len(rocks)-len(remove),removed_rocks=len(remove),wirt_route_cells=len(path))

def fence_faces(cells):
 """Merge collinear exposed edges; keep complete tops and the same footprint."""
 from collections import defaultdict
 faces=[];height=192;edges=defaultdict(list);tops=defaultdict(list)
 def quad(points,u=32):faces.append([0]+[v for p in points for v in p]+[0,0,u,0,u,79,0,79]+[0])
 def runs(values):
  values=sorted(values);a=last=values[0]
  for n in values[1:]:
   if n!=last+1:yield a,last+1;a=n
   last=n
  yield a,last+1
 for x,z in cells:
  if(x,z-1)not in cells:edges[0,z].append(x)
  if(x,z+1)not in cells:edges[1,z+1].append(x)
  if(x-1,z)not in cells:edges[2,x].append(z)
  if(x+1,z)not in cells:edges[3,x+1].append(z)
  tops[z].append(x)
 for (side,plane),values in sorted(edges.items()):
  for first,last in runs(values):
   a,b,p=first*256,last*256,plane*256
   points=([(a,0,p),(b,0,p),(b,height,p),(a,height,p)]if side==0 else
           [(b,0,p),(a,0,p),(a,height,p),(b,height,p)]if side==1 else
           [(p,0,b),(p,0,a),(p,height,a),(p,height,b)]if side==2 else
           [(p,0,a),(p,0,b),(p,height,b),(p,height,a)])
   quad(points,32*(last-first))
 for z,values in sorted(tops.items()):
  for first,last in runs(values):
   a,b,p=first*256,last*256,z*256;quad([(a,height,p),(b,height,p),(b,height,p+256),(a,height,p+256)],32*(last-first))
 return faces

def fence_bounds(faces):
 """Exact world-space bounds; avoid recomputing static geometry every frame."""
 return [[min(f[1:13:3]),min(f[3:13:3]),max(f[1:13:3]),max(f[3:13:3])]for f in faces]
