"""Batch the Android scene's transformed Unity meshes for the ADV rasterizer."""
from bake import *
from UnityPy.helpers.MeshHelper import MeshHandler
from scipy.spatial import cKDTree
from scipy.spatial.transform import Rotation
import fast_simplification as fs
from collections import defaultdict
scene=data('scene')
instances=defaultdict(list)
for m in scene['meshes']:
    if m['g']!='board' and m['m'] not in ('sm_godrays','sphere','plane','cube') and m not in instances[m['m']]:
        instances[m['m']].append(m)
shapes={}
for e in apk.infolist():
    if len(e.filename.split('/')[-1])!=32:continue
    with apk.open(e) as fp:head=fp.read(150)
    if head[8:12]!=b'\0\0\0\x16' or struct.unpack_from('<I',head,head.index(0,48)+10)[0]!=21:continue
    env=UnityPy.load(apk.read(e))
    for o in env.objects:
        if o.type.name!='Mesh':continue
        name=o.peek_name().lower()
        if name not in instances:continue
        mesh=MeshHandler(o.read());mesh.process()
        v0=np.asarray(mesh.m_Vertices)
        # Unity uses indices relative to baseVertex in each material section.
        tri=np.vstack([np.asarray(a,int)+sub.baseVertex for a,sub in zip(mesh.get_triangles(),mesh.src.m_SubMeshes) if len(a)])
        assert tri.min()>=0 and tri.max()<len(v0)
        v,ind=np.unique(v0.round(5),axis=0,return_inverse=True)
        f=ind.reshape(-1)[tri]
        f=f[(f[:,0]!=f[:,1])&(f[:,1]!=f[:,2])&(f[:,0]!=f[:,2])]
        textures=[a for a in env.objects if a.type.name=='Texture2D' and a.peek_name().lower().endswith(('_c','_basecolor','_albedo','_d'))]
        if name=='sm_wall03':textures.sort(key=lambda t:'toilet_wall' not in t.peek_name().lower())
        tex=np.array(resize(textures[0].read().image.convert('RGB'),128,128)) if textures else None
        uv=np.asarray(mesh.m_UV0)[:,:2] if mesh.m_UV0 else None
        shapes[name]=(v,f,tex,uv,v0)
print(len(shapes),'meshes; omitted',set(instances)-set(shapes))
surfaces=['sm_floor01','sm_table01','sm_wall01','sm_backroom01','sm_wall03']
from stage import render,load
cabinet=render(load(),0).crop((40,0,200,120))
with (dest/'surface.bin').open('wb') as atlas:
    for kind in surfaces:
        src=Image.fromarray(shapes[kind][2]).convert('RGBA')
        a=np.array(src,dtype=float);a[:,:,:3]=np.clip(a[:,:,:3]*[.62,.39,.62]+[10,4,13],0,255)
        atlas.write(encode(resize(Image.fromarray(a.astype('u1')),48,48)))
    atlas.write(encode(cabinet))
    for i in range(3):
        atlas.write(encode(resize(crop(texture(f't_specialart_0{i}0')),28,20)))
def build(scale):
    out=bytearray();count=0;faces=0
    for name,(v,f,tex,uv,v0) in shapes.items():
        if name=='sm_shelf01' or name.startswith(('sm_sidebottle','sm_centerbottle')):continue
        limit=int((160 if name in ('sm_wall01','sm_backroom01','sm_shelf01','sm_floor01','sm_table01') else 68 if len(instances[name])==1 else 38)*scale)
        if name in ('sm_wall03','sm_backroom01','sm_wall01'):
            # Keep original wall planes. Collapsing through the staircase can
            # generate a giant triangle across the interior of the washroom.
            if name=='sm_wall03':f=f[v[f].mean(axis=1)[:,0]>8]
            a,b,c=v[f].transpose(1,0,2)
            order=np.argsort(np.linalg.norm(np.cross(a-b,a-c),axis=1))[::-1]
            for limit in range(min(230,len(f)),0,-1):
                if len(np.unique(f[order[:limit]]))<=255:break
            f=f[order[:limit]]
        elif len(f)>limit:v,f=fs.simplify(v,f.astype('i4'),target_count=limit)
        if not len(f):continue
        if len(f)>max(limit*2,120) or len(v)>255:
            box=v.max(0)-v.min(0)
            for step in (16,10,7,5,4,3):
                _,index,cells=np.unique(np.round((v-v.min(0))*step/(box+.00001)),axis=0,return_index=True,return_inverse=True)
                g=cells.reshape(-1)[f]
                g=g[(g[:,0]!=g[:,1])&(g[:,1]!=g[:,2])&(g[:,0]!=g[:,2])]
                g=np.unique(np.sort(g,axis=1),axis=0)
                if len(g)<=max(120,limit*2) and len(index)<=255:break
            v=v[index];f=g
            if len(f)>max(limit*2,120):
                a,b,c=v[f].transpose(1,0,2)
                f=f[np.argsort(np.linalg.norm(np.cross(a-b,a-c),axis=1))[-max(limit*2,120):]]
            if not len(f):continue
        v,inv=np.unique(v[f].reshape(-1,3),axis=0,return_inverse=True);f=inv.reshape(-1,3)
        albedo=np.full((len(f),3),[112,70,62],float)
        if tex is not None and uv is not None:
            p=uv[cKDTree(v0).query(v)[1]][f].mean(1)
            tx,ty=np.int32((p%1)*128).T
            albedo=tex[127-ty,tx].astype(float)*.78+[26,11,14]
        if 'bottle' in name:albedo[:]=[150,27,84]
        mat=surfaces.index(name)+1 if name in surfaces and uv is not None else 0
        if mat:
            coords=uv[cKDTree(v0).query(v)[1]]
            if mat<=5:coords=np.where((coords>=0)&(coords<=1),coords,coords%1)
            coords=np.round(np.clip(coords*[1,-1]+[0,1],0,1)*47).astype('u1')
        for m in instances[name]:
            xyz=Rotation.from_quat(m['q']).apply(v*m['s'])+m['p']
            if np.abs(xyz).max()>=32:continue
            a,b,c=xyz[f].transpose(1,0,2);center=(a+b+c)/3
            normal=np.cross(a-b,a-c);normal/=np.linalg.norm(normal,axis=1)[:,None]+1.e-6
            light=.31+.44*np.abs(normal@[-.41,.84,.35])
            for lamp in [[0,2,-2.6],[3,2,-1],[-3,2,-2],[6,2,-4],[14,-4,-6]]:
                light+=1.2/(1+np.sum((center-lamp)**2,axis=1))
            rgb=albedo*light[:,None]*[.72,.46,.66]+[7,2,10]
            if 'candle' in name or 'lamp' in name:rgb+=np.array([115,47,19])
            r,g,b=np.uint16(np.clip(rgb,0,255)).T
            color=(r>>3)<<11|(g>>2)<<5|(b>>3)
            out+=struct.pack('<HH',len(v)+mat*256,len(f))
            out+=np.round(xyz*1024).astype('<i2').tobytes()
            if mat:out+=coords.tobytes()
            out+=np.column_stack((f,color&255,color>>8)).astype('u1').tobytes()
            if len(out)%2:out.append(0)
            faces+=len(f);count+=1
    # Keep the wrought-iron grille and every bottle at oblique angles. Flatten
    # only the inside of the cabinet; its surroundings retain their own depth.
    out+=struct.pack('<HH',4+6*256,2)
    out+=np.round(np.array([[x,y,-3.56] for x in (1.76,-1.76) for y in (3.17,.43)])*1024).astype('<i2').tobytes()
    out+=bytes([0,0,0,119,159,0,159,119,0,1,2,0,0,2,1,3,0,0])
    print(count,faces,len(out))
    return out
for s in (1.25,1,.85,.7,.65,.6,.55,.5,.4):
    blob=build(s)
    if len(blob)<=96300:break
assert len(blob)<=96300
(dest/'rooms.bin').write_bytes(struct.pack('<I',len(blob))+blob)
