import bpy as b,sys,math,os,struct,array
from mathutils import Vector
def export(fn,name,filter=lambda o:True,turn=0,clip=None,width=None):
 b.ops.wm.read_factory_settings(use_empty=True)
 b.ops.import_scene.gltf(filepath=os.path.abspath(fn))
 objs=[o for o in b.context.scene.objects if o.type=='MESH' and filter(o)]
 def rot(v):return Vector((math.cos(turn)*v.x-math.sin(turn)*v.y,math.sin(turn)*v.x+math.cos(turn)*v.y,v.z))
 bounds=[rot(o.matrix_world@v.co) for o in objs for v in o.data.vertices]
 lo=Vector([min(v[i] for v in bounds) for i in range(3)]);hi=Vector([max(v[i] for v in bounds) for i in range(3)])
 center=(hi+lo)/2;center.z=lo.z
 scale=(width/(hi.x-lo.x)) if width else 1
 tex=[];cache={};mcache={};tri=[]
 def color(x):return max(0,min(1,x))**(1/2.2)
 def material(m):
  if m in mcache:return mcache[m]
  col=[.8,.8,.8];tid=-1
  if m and m.node_tree:
   n=next((n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED'),None)
   if n:
    s=n.inputs['Base Color'];col=[color(c) for c in s.default_value[:3]]
    if s.is_linked:
     im=s.links[0].from_node
     if im.type=='TEX_IMAGE' and im.image:
      img=im.image
      if img.name not in cache:
       cp=img.copy();w,h=cp.size;ss=min(1,1024/max(w,h));cp.scale(max(1,int(w*ss)),max(1,int(h*ss)));w,h=cp.size
       import numpy as np
       p=np.empty(w*h*4,dtype=np.float32);cp.pixels.foreach_get(p)
       pix=(np.clip(p.reshape(-1,4)[:,:3],0,1)*255).astype(np.uint8).tobytes()
       cache[img.name]=len(tex);tex.append((w,h,pix));b.data.images.remove(cp)
      tid=cache[img.name];col=[1,1,1]
  mcache[m]=(col,tid);return col,tid
 for o in objs:
  mesh=o.data;mesh.calc_loop_triangles();uv=mesh.uv_layers.active
  for tr in mesh.loop_triangles:
   xyz=[(rot(o.matrix_world@mesh.vertices[i].co)-center)*scale for i in tr.vertices]
   if clip is not None and any(v.z>clip for v in xyz):continue
   mat=o.material_slots[tr.material_index].material if len(o.material_slots)>tr.material_index else None
   c,tid=material(mat)
   d=[]
   for v,l in zip(xyz,tr.loops):
    u=uv.data[l].uv if uv else (0,0)
    d.extend([*v,*u])
   tri.append(struct.pack('<18fi',*d,*c,tid))
 path='v2/eco05/models/'+name+'.bin'
 with open(path,'wb') as f:
  f.write(struct.pack('<II',len(tri),len(tex)))
  for w,h,pix in tex:f.write(struct.pack('<II',w,h));f.write(pix)
  f.write(b''.join(tri))
 print('EXPORTED',name,len(tri),len(tex),'bounds',lo,hi,scale,flush=True)
# Export full home geometry and selected vehicle assets.
export("refs/low_poly_suburban_house_with_interior.glb","house",width=12)
export('refs/stylistic_suburban_house.glb','neighbor',turn=0,width=7)
export('refs/low_poly_trucks.glb','truck',lambda o:o.name.startswith('Truck.3'),width=6)
export('refs/low_poly_excavator.glb','excavator',lambda o:o.name!='Icosphere',width=5.2)
