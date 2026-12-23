"""Blender CPU: reproducible low-poly candidates, source-derived 8-colour tiles.
No runtime asset registration. Run blender -b -t 4 --python this_file.
"""
import bpy,math,json,random,struct
from pathlib import Path
from mathutils import Vector
R=Path(__file__).resolve().parents[2];P=R/'source_assets/props_review';O=R/'build/prop-review';O.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
mats={}
for name in ['stone','wood','chest-front','chest-side','chest-top','barrel-wood','foliage']:
 m=bpy.data.materials.new(name);m.use_nodes=True;t=m.node_tree.nodes.new('ShaderNodeTexImage');t.image=bpy.data.images.load(str(P/f'{name}.png'));t.interpolation='Closest';t.extension='REPEAT';p=m.node_tree.nodes.get('Principled BSDF');m.node_tree.links.new(t.outputs['Color'],p.inputs['Base Color']);p.inputs['Roughness'].default_value=1
 if name=='foliage':m.node_tree.links.new(t.outputs['Alpha'],p.inputs['Alpha']);m.surface_render_method='DITHERED'
 mats[name]=m
for name,col in [('iron',(80,80,72)),('inside',(8,8,8)),('cutwood',(96,56,24))]:
 m=bpy.data.materials.new(name);m.diffuse_color=tuple(v/255 for v in col)+(1,);mats[name]=m
objects=[];stats=[];parts=[]
def mesh(name,vs,fs,material,uvs=None):
 me=bpy.data.meshes.new(name);me.from_pydata(vs,[],fs);me.update();ob=bpy.data.objects.new(name,me);bpy.context.collection.objects.link(ob);me.materials.append(mats[material]);uv=me.uv_layers.new()
 for poly in me.polygons:
  default=[(0,0),(1,0),(1,1),(0,1)] if len(poly.loop_indices)==4 else [(0.5+math.cos(j*math.tau/len(poly.loop_indices))*.5,.5+math.sin(j*math.tau/len(poly.loop_indices))*.5) for j in range(len(poly.loop_indices))]
  for j,li in enumerate(poly.loop_indices):uv.data[li].uv=uvs[poly.index][j] if uvs else default[j]
 parts.append(ob);return ob

def box(name,loc,scale,material):
 x,y,z=loc;a,b,c=[v/2 for v in scale]
 vs=[(x+dx*a,y+dy*b,z+dz*c) for dx,dy,dz in [(-1,-1,-1),(1,-1,-1),(1,1,-1),(-1,1,-1),(-1,-1,1),(1,-1,1),(1,1,1),(-1,1,1)]]
 ob=mesh(name,[(vx-x,vy-y,vz-z) for vx,vy,vz in vs],[(0,3,2,1),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7),(4,5,6,7)],material);ob.location=loc;return ob

def stem(name,a,b,r0,r1,sides=4,material='wood',cap=True):
 a,b=Vector(a),Vector(b);d=(b-a).normalized();u=d.cross(Vector((0,1,0))).normalized();v=d.cross(u);vs=[]
 for p,r in [(a,r0),(b,r1)]:
  vs.extend([p+r*(u*math.cos(i*math.tau/sides)+v*math.sin(i*math.tau/sides)) for i in range(sides)])
 fs=[(i,(i+1)%sides,(i+1)%sides+sides,i+sides) for i in range(sides)]
 if cap:fs.append(tuple(range(sides,2*sides)))
 return mesh(name,vs,fs,material)

def finish(name):
 global parts
 bpy.ops.object.select_all(action='DESELECT')
 for ob in parts:ob.select_set(True)
 bpy.context.view_layer.objects.active=parts[0];bpy.ops.object.join();ob=bpy.context.object;ob.name=name;bpy.context.scene.cursor.location=(0,0,0);bpy.ops.object.origin_set(type='ORIGIN_CURSOR');ob.data.calc_loop_triangles();n=len(ob.data.loop_triangles)
 bpy.ops.export_scene.gltf(filepath=str(O/f'{name}.glb'),export_format='GLB',use_selection=True)
 # Runtime candidate format estimate: int16 XYZ + uint16 triangle indices +
 # byte UV per corner + material byte/triangle. Review only, not linked.
 # Compact review mesh: Q8 XYZ; u16 triangle indices; byte UV/material.
 blob=bytearray(struct.pack('<4sHH',b'P3D1',len(ob.data.vertices),n))
 for v in ob.data.vertices:blob.extend(struct.pack('<3h',*[round(c*256) for c in v.co]))
 material_names=list(mats)
 for t in ob.data.loop_triangles:
  blob.extend(struct.pack('<3H',*t.vertices))
  for li in t.loops:blob.extend(bytes(max(0,min(255,round(c*255))) for c in ob.data.uv_layers.active.data[li].uv))
  blob.append(material_names.index(ob.data.materials[t.material_index].name))
 (O/f'{name}.p3d').write_bytes(blob)
 stats.append(dict(name=name,vertices=len(ob.data.vertices),triangles=n,geometry_estimate_bytes=len(ob.data.vertices)*6+n*13,packed_mesh_bytes=len(blob)))
 objects.append(ob);ob.hide_render=True;parts=[]

def tree(leaf=False):
 stem('trunk',(0,0,0),(.12,.04,1.9),.18,.07,5)
 stem('leader',(.12,.04,1.8),(-.1,.1,3.1),.075,.015,4)
 for a,b,c in [((.03,0,1.1),(-.7,.08,1.9),(-1,.12,2.5)),((.08,0,1.5),(.65,.1,2.1),(.9,.15,2.75)),((.11,.03,1.8),(-.4,.5,2.4),(-.5,.7,2.9)),((.08,0,1.3),(.1,-.6,1.9),(.35,-.85,2.2))]:
  stem('branch',a,b,.065,.035);stem('twig',b,c,.035,.006,3)
  if leaf:
   center=Vector(c);w=.7;h=.8
   # Two crossed sparse source-alpha cards per branch cluster, 16 tris total.
   for d in [Vector((1,0,0)),Vector((0,1,0))]:
    mesh('foliage',[center-d*w/2,center+d*w/2,center+d*w/2+Vector((0,0,h)),center-d*w/2+Vector((0,0,h))],[(0,1,2,3)],'foliage')
 for i in range(4):
  a=i*math.pi/2;stem('root',(0,0,.15),(.45*math.cos(a),.45*math.sin(a),.02),.1,.02,3)
 finish('tree-autumn' if leaf else 'tree-bare')
tree();tree(True)
for name,size in [('rock-small',.55),('rock-large',1)]:
 # Eight-sided irregular shoulder and a raised crown, shared stone tile.
 vs=[]
 for j,(r,z) in enumerate([(1,0),(.8,.55),(.35,.9)]):
  for i in range(6):
   a=i*math.tau/6;rr=r*(1+.12*math.sin(i*3+j));vs.append((math.cos(a)*rr*size,math.sin(a)*rr*size*.8,z*size*(1+.09*math.cos(i))))
 fs=[(j*6+i,j*6+(i+1)%6,(j+1)*6+(i+1)%6,(j+1)*6+i) for j in range(2) for i in range(6)]+[tuple(range(12,18))]
 mesh(name,vs,fs,'stone');finish(name)
for opened in [False,True]:
 # Six-sided body, source front texture; removable top/hinged lid.
 body=box('body',(0,0,.32),(1.4,.85,.64),'chest-front')
 body.data.materials.append(mats['chest-side'])
 body.data.polygons[2].material_index=body.data.polygons[4].material_index=1
 if opened:
  # Replace the top with a recessed hollow, four inner sides and a rim.
  import bmesh
  bm=bmesh.new();bm.from_mesh(body.data);bm.faces.ensure_lookup_table();bmesh.ops.delete(bm,geom=[bm.faces[-1]],context='FACES_ONLY');bm.to_mesh(body.data);bm.free()
  vs=[(-.62,-.345,.12),(.62,-.345,.12),(.62,.345,.12),(-.62,.345,.12),(-.62,-.345,.64),(.62,-.345,.64),(.62,.345,.64),(-.62,.345,.64)]
  mesh('interior',vs,[(0,1,2,3),(0,4,5,1),(1,5,6,2),(2,6,7,3),(3,7,4,0)],'inside')
  for a,b,c,d in [((-.7,-.425),(.7,-.425),(.62,-.345),(-.62,-.345)),((.7,-.425),(.7,.425),(.62,.345),(.62,-.345)),((.7,.425),(-.7,.425),(-.62,.345),(.62,.345)),((-.7,.425),(-.7,-.425),(-.62,-.345),(-.62,.345))]:
   mesh('rim',[(x,y,.64) for x,y in [a,b,c,d]],[(0,1,2,3)],'chest-top')
  lid=box('lid',(0,.4,.98),(1.4,.08,.65),'chest-top');lid.rotation_euler.x=math.radians(-12)
 else:lid=box('lid',(0,0,.69),(1.4,.85,.1),'chest-top')
 # Front lock only; existing painted source straps stay texture details.
 box('lock',(0,-.44,.5),(.12,.04,.2),'iron')
 finish('chest-large-open' if opened else 'chest-large-closed')
# Barrel with 8 radial sides and three body rings. Bands are painted in tile;
# no extra band geometry, duplicate views or unseen base cap.
vs=[]
for z,r in [(0,.34),(.5,.42),(1,.34)]:
 for i in range(8):a=i*math.tau/8;vs.append((r*math.cos(a),r*math.sin(a),z))
fs=[(j*8+i,j*8+(i+1)%8,(j+1)*8+(i+1)%8,(j+1)*8+i) for j in range(2) for i in range(8)]+[tuple(range(16,24))]
uvs=[]
for j in range(2):
 for i in range(8):uvs.append([(0,j/2),(1,j/2),(1,(j+1)/2),(0,(j+1)/2)])
uvs.append([(.5+math.cos(i*math.tau/8)*.5,.5+math.sin(i*math.tau/8)*.5) for i in range(8)])
mesh('barrel',vs,fs,'barrel-wood',uvs);finish('barrel')
box('crate',(0,0,.48),(.95,.95,.95),'wood')
# One simple diagonal brace on the visible front, second on opposite face.
for y in [-.49,.49]:
 brace=box('brace',(0,y,.48),(.13,.035,1.15),'cutwood');brace.rotation_euler.y=math.radians(42)
finish('crate')
stem('stump',(0,0,0),(0,0,.42),.36,.28,6);stem('broken-branch',(.22,0,.3),(.5,0,.55),.09,.05,4);finish('stump')
# Shared-material combined pack. Images are embedded only once.
bpy.ops.object.select_all(action='DESELECT')
for i,ob in enumerate(objects):ob.location=((i%3)*4,-(i//3)*4,0);ob.select_set(True)
bpy.ops.export_scene.gltf(filepath=str(O/'Town-Props-8Color-Review.glb'),export_format='GLB',use_selection=True)
for ob in objects:ob.location=(0,0,0)
scene=bpy.context.scene;scene.render.engine='CYCLES';scene.cycles.device='CPU';scene.cycles.samples=12;scene.cycles.use_denoising=False
scene.world=bpy.data.worlds.new('World');scene.world.use_nodes=True;scene.world.node_tree.nodes['Background'].inputs[0].default_value=(.22,.24,.26,1);scene.world.node_tree.nodes['Background'].inputs[1].default_value=.8
for loc,power in [((3,-4,7),700),((-4,2,6),500)]:
 bpy.ops.object.light_add(type='AREA',location=loc);l=bpy.context.object;l.data.energy=power;l.data.size=5;l.rotation_euler=(Vector((0,0,1))-l.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add();cam=bpy.context.object;cam.data.type='ORTHO';scene.camera=cam
scene.render.resolution_x=420;scene.render.resolution_y=420;scene.render.resolution_percentage=100;scene.view_settings.view_transform='Standard';scene.render.film_transparent=True
for ob in objects:
 ob.hide_render=False
 top=max((ob.matrix_world@Vector(c)).z for c in ob.bound_box);center=Vector((0,0,top/2));cam.location=center+Vector((4,-6,4));cam.rotation_euler=(center-cam.location).to_track_quat('-Z','Y').to_euler();cam.data.ortho_scale=max(2.1,top*1.2);scene.render.filepath=str(O/f'{ob.name}.png');bpy.ops.render.render(write_still=True);ob.hide_render=True
(P/'material-order.json').write_text(json.dumps(list(mats),indent=2)+'\n')
(P/'geometry.json').write_text(json.dumps(dict(status='REVIEW ONLY',models=stats,triangles_total=sum(s['triangles'] for s in stats),geometry_estimate_bytes=sum(s['geometry_estimate_bytes'] for s in stats),notes=['Trees use true low-poly trunk/branches; autumn tree uses source-alpha foliage cards.','No physics, collision, opening or destruction runtime integrated.','GLB file size is an exchange format, not ROM cost.','Native GBA performance not yet measured.']),indent=2)+'\n')
