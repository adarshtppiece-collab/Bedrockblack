# Optional offline conversion helper for original user GLBs; runtime uses bundled .bin files. Blender is not needed by production.
import bpy,sys,os,math,numpy as np
from mathutils import Vector
base=os.path.abspath('assets_in'); out=os.path.abspath('bedguy-ep003-v1')
items=[('eucalyptus_camaldulensis__river_red_gum.glb','gum',4500),('realistic_cow_3d_model_free.glb','cow',2500),('pelican.glb','pelican',2000),('steam_locomotive_2-8-0.glb','train',9000),('adt_dump_truck.glb','truck',6500),('windmill_pump_farm (1).glb','windmill',2200),('mixed_adult_male.glb','person',3000)]
for file,name,budget in items:
 try:
  bpy.ops.wm.read_factory_settings(use_empty=True)
  bpy.ops.import_scene.gltf(filepath=os.path.join(base,file))
  objs=[o for o in bpy.context.scene.objects if o.type=='MESH']
  total=sum(len(o.data.polygons) for o in objs); cache={}
  faces=[]; colors=[]
  for o in objs:
   bpy.context.view_layer.objects.active=o; o.select_set(True)
   if len(o.data.polygons)>100 and total>budget:
    m=o.modifiers.new('reduce','DECIMATE');m.ratio=max(.005,budget/total);bpy.ops.object.modifier_apply(modifier=m.name)
   mesh=o.data;mesh.calc_loop_triangles();uv=mesh.uv_layers.active
   mats=[]
   for ma in mesh.materials:
    col=np.array([.5,.5,.5]); img=None
    if ma and ma.use_nodes:
     bs=next((n for n in ma.node_tree.nodes if n.type=='BSDF_PRINCIPLED'),None)
     if bs:
      slot=bs.inputs['Base Color'];col=np.array(slot.default_value[:3])
      if slot.is_linked:
       nd=slot.links[0].from_node
       if nd.type=='TEX_IMAGE':img=nd.image
     if img:
      if img.name not in cache:
       w,h=img.size; ar=np.empty(w*h*4,np.float32);img.pixels.foreach_get(ar);cache[img.name]=ar.reshape(h,w,4)
    mats.append((col,cache.get(img.name) if img else None))
   for tri in mesh.loop_triangles:
    vv=[o.matrix_world@mesh.vertices[i].co for i in tri.vertices]
    c,im=mats[tri.material_index] if mats else (np.array([.5]*3),None)
    if im is not None and uv:
     u,v=np.mean([uv.data[i].uv[:] for i in tri.loops],axis=0); h,w=im.shape[:2]; c=im[int(v*h)%h,int(u*w)%w,:3]
    c=np.clip(c,0,1)**(1/2.2)*255
    faces.append([[v.x,v.z,-v.y] for v in vv]); colors.append(c)
  a=np.array(faces,dtype=np.float32); mn=a.min(axis=(0,1));mx=a.max(axis=(0,1)); mid=(mn+mx)/2;mid[1]=mn[1]
  scale=max(mx-mn);a=(a-mid)/scale; c=np.array(colors,dtype=np.float32)
  np.concatenate([a.reshape(-1,9),c],axis=1).astype('<f4').tofile(os.path.join(out,name+'.bin'))
  print('CONVERT',name,len(a),mn,mx,flush=True)
 except Exception as e:print('FAIL',name,repr(e),flush=True)
