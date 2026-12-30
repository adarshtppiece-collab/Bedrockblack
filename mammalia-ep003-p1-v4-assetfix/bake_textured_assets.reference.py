import bpy, numpy as np, pathlib, sys, struct, zipfile
src,dst=map(pathlib.Path,sys.argv[sys.argv.index('--')+1:]);dst.mkdir(exist_ok=True,parents=True)
with zipfile.ZipFile(src/'single_root_4k.gltf.zip') as z:z.extractall(dst/'root')
spec=[('fish_gold','comet_goldfish.glb',10500),('root_system','drift_wood (1).glb',4200),('trunk_ph','driftwood_scan (1).glb',5500),('root_ph',str(dst/'root/single_root_4k.gltf'),4000)]
for name,fn,budget in spec:
 bpy.ops.wm.read_factory_settings(use_empty=True);bpy.ops.import_scene.gltf(filepath=str(src/fn))
 objs=[o for o in bpy.context.scene.objects if o.type=='MESH' and len(o.data.materials) and o.data.uv_layers.active]
 ratio=min(1,budget/sum(len(o.data.polygons) for o in objs)); chunks=[]; mats={}
 for o in objs:
  bpy.context.view_layer.objects.active=o
  if ratio<.95 and len(o.data.polygons)>100:
   m=o.modifiers.new('Surface reduction retaining UV','DECIMATE');m.ratio=ratio
   bpy.ops.object.modifier_apply(modifier=m.name)
  me=o.data;me.calc_loop_triangles()
  v=np.array([o.matrix_world @ a.co for a in me.vertices],np.float32)
  nm=o.matrix_world.to_3x3().inverted().transposed()
  n=np.array([nm @ a.normal for a in me.vertices],np.float32)
  fs=np.array([list(a.vertices) for a in me.loop_triangles]); ls=np.array([list(a.loops) for a in me.loop_triangles]); uv=np.array([a.uv[:] for a in me.uv_layers.active.data],np.float32)[ls]
  mi=[]
  for m in me.materials:
   if m.name not in mats:
    idx=len(mats);mats[m.name]=idx
    im=next(n.image for n in m.node_tree.nodes if n.type=='TEX_IMAGE' and n.image and n.image.colorspace_settings.name=='sRGB')
    if im.packed_file: (dst/f'{name}_{idx}.source').write_bytes(im.packed_file.data)
    else:
     import shutil;shutil.copyfile(bpy.path.abspath(im.filepath),dst/f'{name}_{idx}.source')
   mi.append(mats[m.name])
  mat=np.array([mi[a.material_index] for a in me.loop_triangles],np.float32)
  chunks.append((v[fs],n[fs],uv,mat))
 v,n,uv,mat=map(np.concatenate,zip(*chunks))
 # glTF goldfish has head along +Blender Z; the dorsal fin faces +Y.
 if name=='fish_gold': 
  v=v[:,:,[2,1,0]];v[:,:,2]*=-1;n=n[:,:,[2,1,0]];n[:,:,2]*=-1
 else:
  # Convert Blender Z-up to renderer Y-up.
  v=v[:,:,[0,2,1]];v[:,:,2]*=-1;n=n[:,:,[0,2,1]];n[:,:,2]*=-1
  if name=='root_system':
   # Stand the naturally branching scan up, preserve branch forms.
   v=v[:,:,[1,0,2]];v[:,:,0]*=-1;n=n[:,:,[1,0,2]];n[:,:,0]*=-1
  if name=='root_ph' and np.ptp(v[:,:,0])>np.ptp(v[:,:,2]):
   v=v[:,:,[2,1,0]];v[:,:,0]*=-1;n=n[:,:,[2,1,0]];n[:,:,0]*=-1
 lo=v.reshape(-1,3).min(0);hi=v.reshape(-1,3).max(0);v-=(lo+hi)/2
 if name=='fish_gold':
  scales=np.ones(3)/(hi[0]-lo[0]);v*=scales
  # body centre, rather than asymmetrical drifting fins
  v[:,:,1]+=.012
 elif name=='root_system':
  # Real branching piece centered in the existing V4 root volume, base at riverbed.
  scales=np.array([1.55,1.95,1.45])/(hi-lo);v*=scales;v[:,:,1]+=.79
 elif name=='trunk_ph':
  scales=np.array([.982,.15,.15])/(hi-lo);v*=scales
 else:
  scales=np.array([.29,.18,.98])/(hi-lo);v*=scales
 n/=scales;n/=np.maximum(np.linalg.norm(n,axis=2,keepdims=True),1e-6)
 a=np.concatenate([v.reshape(-1,9),n.reshape(-1,9),uv.reshape(-1,6),mat[:,None]],axis=1).astype('<f4')
 with open(dst/(name+'.bin'),'wb') as f:f.write(struct.pack('<II',len(a),len(mats)));f.write(a.tobytes())
 print('READY',name,len(a),v.reshape(-1,3).min(0),v.reshape(-1,3).max(0),flush=True)
