#!/usr/bin/env python3
# Convert official compressed GLBs to the renderer format with an atlas of per-material colors.
# Requires libassimp5 (with Draco), Pillow, NumPy. Only needed to rebuild checked-in binaries.
import ctypes as c, struct, json, numpy as np, io, sys, tempfile
from pathlib import Path
from PIL import Image
import preprocess_assets as old
def convert(src,out,span,orient,base):
    lib=c.CDLL('libassimp.so.5')
    lib.aiImportFile.argtypes=[c.c_char_p,c.c_uint];lib.aiImportFile.restype=c.c_void_p
    lib.aiExportScene.argtypes=[c.c_void_p,c.c_char_p,c.c_char_p,c.c_uint];lib.aiExportScene.restype=c.c_int
    lib.aiReleaseImport.argtypes=[c.c_void_p]
    with tempfile.TemporaryDirectory() as tmp:
        p=Path(tmp)/'decoded.glb'; sc=lib.aiImportFile(str(src).encode(),8)
        if not sc: raise RuntimeError('Assimp import failed')
        try:
            if lib.aiExportScene(sc,b'glb2',str(p).encode(),0): raise RuntimeError('Assimp export failed')
        finally: lib.aiReleaseImport(sc)
        with p.open('rb') as f:
            f.seek(12);n,_=struct.unpack('<I4s',f.read(8));d=json.loads(f.read(n));n,_=struct.unpack('<I4s',f.read(8));b=f.read(n)
    mats=d['materials']; tile=512; cols=4; rows=(len(mats)+cols-1)//cols
    atlas=np.zeros((rows*tile,cols*tile,3),np.uint8)
    for i,mat in enumerate(mats):
        pbr=mat.get('pbrMetallicRoughness',{}); fac=np.array(pbr.get('baseColorFactor',[1,1,1,1])[:3])
        if 'baseColorTexture' in pbr:
            tex=d['textures'][pbr['baseColorTexture']['index']]
            im=d['images'][tex['source']];bv=d['bufferViews'][im['bufferView']];a=bv.get('byteOffset',0)
            tex=np.asarray(Image.open(io.BytesIO(b[a:a+bv['byteLength']])).convert('RGB').resize((tile,tile),Image.Resampling.LANCZOS))
            tex=(tex*fac).clip(0,255).astype(np.uint8)
        else:
            tex=np.broadcast_to(np.uint8(np.clip(fac**(1/2.2)*255,0,255)),(tile,tile,3))
        atlas[i//cols*tile:(i//cols+1)*tile,i%cols*tile:(i%cols+1)*tile]=tex
    M=old.compute_world_matrices(d); ps=[];uvs=[];ix=[];offset=0
    for k,nd in enumerate(d['nodes']):
        if 'mesh' not in nd or nd.get('name')=='_root': continue
        for p in d['meshes'][nd['mesh']]['primitives']:
            v=old.read_accessor(d,b,p['attributes']['POSITION']);v=(np.column_stack([v,np.ones(len(v))])@M[k].T)[:,:3]
            if orient: v=v[:,[1,0,2]]*[-1,1,1] # rotate side-mounted probe, axis X -> Y
            uv=old.read_accessor(d,b,p['attributes']['TEXCOORD_0']).copy() if 'TEXCOORD_0' in p['attributes'] else np.full((len(v),2),.5)
            # Assimp GLB exporter outputs glTF UVs. Clamp atlas coordinates away from neighboring tiles.
            uv=np.clip(uv,0,1); mat=p.get('material',0)
            uv[:,0]=(mat%cols*tile+2+uv[:,0]*(tile-5))/(cols*tile-1)
            uv[:,1]=(mat//cols*tile+2+uv[:,1]*(tile-5))/(rows*tile-1)
            ids=old.read_accessor(d,b,p['indices']).astype(np.int32)
            ix.append(ids+offset);ps.append(v);uvs.append(uv);offset+=len(v)
    a=np.vstack(ps);a-=.5*(a.min(0)+a.max(0));a*=span/max(np.ptp(a,axis=0))
    if base:a[:,1]-=a[:,1].min()
    a=a.astype(np.float32);uv=np.vstack(uvs).astype(np.float32);idx=np.concatenate(ix)
    with Path(out).open('wb') as f:
        f.write(struct.pack('<5i',len(a),len(idx),1,atlas.shape[1],atlas.shape[0]))
        f.write(uv.tobytes());f.write(idx.tobytes());f.write(atlas.tobytes());f.write(a.tobytes())
    print(out,len(a),len(idx)//3,a.min(0),a.max(0))
if __name__=='__main__':
    convert('assets_src/huygens_official.glb','huygens.bin',2,True,True)
    convert('assets_src/cassini_official.glb','cassini.bin',3.2,False,False)
