"""Unity streamed Transform curves -> quantized 3D keyframes (no screen pixels)."""
import struct,zlib
from functools import lru_cache
import numpy as np
from scipy.spatial import cKDTree
from scipy.spatial.transform import Rotation
import fast_simplification as fs
from source import assets,dest
from UnityPy.helpers.MeshHelper import MeshHandler

def track(name,count):
    anim=bank['AnimationClip'][name].read()
    clip=anim.m_MuscleClip.m_Clip.data
    assert not clip.m_DenseClip.m_CurveCount
    stream=clip.m_StreamedClip
    buf=np.array(stream.data,dtype='<u4').tobytes()
    curves=[[] for i in range(stream.curveCount)]
    offset=0
    while offset<len(buf):
        time,n=struct.unpack_from('<fi',buf,offset);offset+=8
        for _ in range(n):
            i,*coef=struct.unpack_from('<i4f',buf,offset);offset+=20
            curves[i].append((time,*coef))
    times=np.linspace(0,anim.m_MuscleClip.m_StopTime,count)
    channels=[]
    for keys in curves:
        keys=np.array(keys)
        i=np.maximum(0,np.searchsorted(keys[:,0],times,side='right')-1)
        t,a,b,c,d=keys[i].T
        dt=np.where(t<0,0,times-t)
        channels.append(((a*dt+b)*dt+c)*dt+d)
    channels.extend(np.full(count,f) for f in clip.m_ConstantClip.data)
    channels=np.array(channels).T
    index=0;out={}
    for v in anim.m_ClipBindingConstant.genericBindings:
        size=1
        if v.typeID==4:
            size=4 if v.attribute==2 else 3
            out[v.path,v.attribute]=channels[:,index:index+size]
        index+=size
    assert index==channels.shape[1]
    return out

def xyz(v):return [v.x,v.y,v.z]
def paths(t):
    names=[]
    while t:
        names.insert(0,t.m_GameObject.read().m_Name)
        t=t.m_Father.read() if t.m_Father.m_PathID else None
    return names

def motion(t,curves,n):
    names=paths(t)
    keys=[zlib.crc32('/'.join(names[k:]).encode()) for k in range(len(names))]
    def get(attr):
        return next((curves[key,attr] for key in keys if (key,attr) in curves),None)
    q=t.m_LocalRotation
    rot=get(4);quat=get(2);p=get(1);s=get(3)
    mat=np.tile(np.eye(4),(n,1,1))
    mat[:,:3,3]=xyz(t.m_LocalPosition) if p is None else p
    # Unity applies rotations around fixed axes in Z, X, Y order.
    r=Rotation.from_quat([*xyz(q),q.w] if quat is None else quat) if rot is None else Rotation.from_euler('zxy',rot[:,[2,0,1]],degrees=True)
    mat[:,:3,:3]=r.as_matrix()*(xyz(t.m_LocalScale) if s is None else s[:,None,:])
    return mat

def world(curves,n,root):
    @lru_cache(None)
    def pose(id):
        if id==root:return np.tile(np.eye(4),(n,1,1))
        t=f.objects[id].read()
        return pose(t.m_Father.m_PathID)@motion(t,curves,n)
    return pose

@lru_cache(None)
def texture(name):
    im=bank['Texture2D'][name].read().image.convert('RGB')
    im.thumbnail((768,768))
    return np.array(im)

def reduce(mesh,tex,target,cut=False,weld=False):
    m=MeshHandler(mesh);m.process()
    src=np.array(m.m_Vertices)
    faces=np.vstack([np.asarray(a,int) for a in m.get_triangles() if len(a)])
    if cut:faces=faces[src[faces,1].max(1)>.38]
    ids,faces=np.unique(faces,return_inverse=True)
    faces=faces.reshape(-1,3)
    base=src[ids]
    original=base
    topology=faces
    if weld:
        # UV and hard-normal seams would become open edges during simplification.
        base,indices=np.unique(base.round(5),axis=0,return_inverse=True)
        topology=indices.ravel()[faces]
    if len(topology)>target:
        v,tri=fs.simplify(base.copy(),topology.astype('i'),target_count=target)
    else:v,tri=base,topology
    nearest=ids[cKDTree(original).query(v)[1]]
    colors=np.tile([168,179,174],(len(tri),1))
    if tex and m.m_UV0 and len(tri):
        uv=np.array(m.m_UV0)[:,:2]
        idx=cKDTree(original[faces].mean(1)).query(v[tri].mean(1))[1]
        u,vv=uv[ids[faces[idx]]].mean(1).T
        im=texture(tex);h,w=im.shape[:2]
        colors=im[((1-vv)*h).astype(int)%h,(u*w).astype(int)%w]
    return m,nearest,np.column_stack([v,np.ones(len(v))]),tri,colors

def patient_uv(handler,v,tri,rect):
    # Resolve each corner relative to its face, so a welded seam can still
    # address two different places on the original texture.
    src=np.array(handler.m_Vertices)
    faces=np.vstack([np.asarray(a,int) for a in handler.get_triangles() if len(a)])
    uv=np.array(handler.m_UV0)[:,:2]
    center=src[faces].mean(1)
    xyz=v[tri,:3]
    anchor=uv[faces[cKDTree(center).query(xyz.mean(1))[1]]].mean(1)
    dist,ids=cKDTree(src).query(xyz,k=min(10,len(src)))
    penalty=np.linalg.norm(uv[ids]-anchor[:,None,None,:],axis=-1)
    choices=(dist+penalty*.045).argmin(-1)
    corner=uv[np.take_along_axis(ids,choices[...,None],axis=-1)[...,0]]
    x,y,w,h=rect
    return np.round([x,y]+np.clip(corner*[1,-1]+[0,1],0,1)*[w-1,h-1]).astype('u1')

def patient():
    clips=[('Patient_Idle',266),('Patient_Mouth_Open',7),('Patient_Mouth_Closed',7),
           ('Patient_FallDown',14),('Patient_GetUp',14),('Patient_Death',12),
           ('Patient_Death_02',12),('Patient_Death_03',12),
           ('EyeMachine_Extract_Item',16),('ForceFeed_Item',16),('Labotomy',16),
           ('ToothPliers',16),('ShockTherapy_Item',16),('Rest',1),
           ('Item_Tray_Look',20),('EyeMachine_Feed_Item',16),
           ('EyeMachine_Extract_Player_01_Item',16),('ForceFeed_Player_01_Item',16),
           ('ToothPliers_Item_Player_01',16),('ShockTherapy_Player_01_Item',16)]
    parts=[];deltas=[];regions=[];skin='Character_T_Character_Skin_AlbedoTransparency'
    from PIL import Image
    atlas=Image.new('RGB',(128,96))
    coords=[]
    rects={skin:(0,0,96,96),'Eye_02':(96,0,32,32),
           'Clothes_T_Clothes_Dirty_AlbedoTransparency':(96,32,32,40),
           'Teeth_Tongue_T_Mouth_AlbedoTransparency':(96,72,32,24)}
    for tex,(x,y,w,h) in rects.items():
        im=bank['Texture2D'][tex].read().image.convert('RGB').resize((w,h),Image.Resampling.LANCZOS)
        if tex.startswith('Clothes'):
            a=np.array(im,dtype=float)
            a=(a-a.mean((0,1)))*1.6+a.mean((0,1))
            im=Image.fromarray(np.clip(a*[.65,1,1.3]+[2,7,18],0,255).astype('u1'))
        atlas.paste(im,(x,y))
    for ob in f.objects.values():
        if ob.type.name!='SkinnedMeshRenderer':continue
        o=ob.read();t=o.m_GameObject.read().m_Component[0].component.read()
        names=paths(t);name=names[-1]
        if names[0]!='Unit':continue
        budget={'Fullbody':1460,'Shirt':190,'Eye_L':86,'Eye_R':86,'Nose':54,'Ear_L':42,'Ear_R':42,
                'Top_Gum':50,'Bottom_Gum':50,'Tongue':42,'wrist_band':36}.get(name)
        if 'Tooth' in name:budget=14 if 'Front_' in name else 8
        if not budget:continue
        tex='Eye_02' if name.startswith('Eye_') else 'Clothes_T_Clothes_Dirty_AlbedoTransparency' if name=='Shirt' else skin
        mesh=o.m_Mesh.read()
        if 'Tooth' in name or 'Gum' in name or name=='Tongue':tex='Teeth_Tongue_T_Mouth_AlbedoTransparency'
        m,nearest,v,tri,col=reduce(mesh,tex,budget,name in ('Fullbody','Shirt'),True)
        coords.append(patient_uv(m,v,tri,rects[tex]))
        if name=='wrist_band':col[:]=[65,80,138]
        if name=='Shirt':col=np.clip(col.astype(float)*[.77,1.08,1.31]+[3,7,18],0,255)
        # Retain all body, eye and ear blend channels on the reduced topology.
        blend=np.zeros((54,len(v),3))
        shapes=mesh.m_Shapes
        bases={'Fullbody':0,'Eye_L':32,'Eye_R':38,'Ear_L':44,'Ear_R':49}
        region=0
        if name=='Fullbody' or name=='Nose' or name.startswith('Ear'):region=1
        if name=='Eye_L':region=2
        if name=='Eye_R':region=3
        if 'Tooth' in name:region=4+sum(k>=4 for k,_ in regions)
        regions.append((region,len(tri)))
        for shapeID in range(len(shapes.shapes) if name in bases else 0):
            index=bases[name]+shapeID
            shape=shapes.shapes[shapeID]
            vec={d.index:xyz(d.vertex) for d in shapes.vertices[shape.firstVertex:shape.firstVertex+shape.vertexCount]}
            blend[index]=[vec.get(k,[0,0,0]) for k in nearest]
        deltas.append(blend)
        bones=np.array(m.m_BoneIndices)[nearest]
        weights=np.ones_like(bones) if m.m_BoneWeights is None else np.array(m.m_BoneWeights)[nearest]
        bind=np.array([[[getattr(q,f'e{i}{j}') for j in range(4)] for i in range(4)] for q in mesh.m_BindPose])
        parts.append((name,o.m_Bones,bind,bones,weights,v,tri,col))
        if name=='Fullbody':root=o.m_Bones[0].read().m_Father.read().m_Father.m_PathID
    assert len(parts)==39
    atlas=atlas.quantize(256)
    rgb=np.array(atlas.getpalette(),dtype='u2').reshape(-1,3)
    palette=(rgb[:,0]>>3)<<11|(rgb[:,1]>>2)<<5|(rgb[:,2]>>3)
    assert len(palette)==256
    (dest/'skin.bin').write_bytes(palette.astype('<u2').tobytes()+atlas.tobytes()+np.vstack(coords).tobytes())
    morph=np.concatenate(deltas,axis=1)
    tags=b''.join(bytes([region])*n for region,n in regions)
    (dest/'morph.bin').write_bytes(np.clip(np.round(morph*640),-127,127).astype('i1').tobytes()+tags)
    poses=[]
    for name,n in clips:
        curves=track(name,n) if name!='Rest' else {}
        if 'Mouth' in name or name=='Item_Tray_Look':
            # The additive face tracks inherit the seated base pose.
            curves={**track('Patient_Idle',1),**curves}
        pose=world(curves,n,root)
        frame=[]
        for part,refs,bind,bones,weights,v,tri,col in parts:
            xyzs=np.zeros((n,len(v),3))
            for idx in np.unique(bones):
                inds,slots=np.where((bones==idx)&(weights>0))
                if not len(inds):continue
                bone=pose(refs[idx].m_PathID)@bind[idx]
                xyzs[:,inds]+=(v[inds]@bone[:,:3,:].transpose(0,2,1))*weights[inds,slots,None]
            frame.append(xyzs)
            if part=='Fullbody':print(name,xyzs[0].min(0).round(2),xyzs[0].max(0).round(2))
        poses.append(np.concatenate(frame,axis=1))
    frames=np.concatenate(poses)
    print('Patient',frames.shape,sum(len(p[-2]) for p in parts))
    return frames,[x[-2] for x in parts],[x[-1] for x in parts],[len(x[-3]) for x in parts]

def item(i):
    clips=['Centrifuge','Replicator_open','Amplifier_Anim','DrugTest_Open','EyeMachine_Extract_Item',
           'ForceFeed_Item','Hammer_Slam','HealthVaccine_Anim','Labotomy','ToothPliers',None,
           'ShockTherapy_Item',None,None,'Syringe_anim']
    raw=f.objects[8148+i].get_raw_data()
    pos=raw.index(b'Sheet1/Item_Desc_')
    pos=(raw.index(b'\0',pos)+3)//4*4
    offset=pos+28+12*struct.unpack_from('<I',raw,pos+20)[0]
    prefab=struct.unpack_from('<I',raw,offset)[0]
    go=struct.unpack_from('<q',f.objects[prefab].get_raw_data(),4)[0]
    root=f.objects[go].read().m_Component[0].component
    n=16 if clips[i] else 1
    pose=world(track(clips[i],n) if clips[i] else {},n,root.m_PathID)
    pieces=[]
    def walk(t):
        g=t.m_GameObject.read()
        comp={x.component.deref().type.name:x.component for x in g.m_Component}
        if 'MeshFilter' in comp and 'MeshRenderer' in comp:
            m=comp['MeshFilter'].read().m_Mesh
            if m.m_PathID and not m.m_FileID:
                mesh=m.read();tex=None
                for mat in comp['MeshRenderer'].read().m_Materials:
                    if not mat.m_PathID or mat.m_FileID:continue
                    for key,v in mat.read().m_SavedProperties.m_TexEnvs:
                        if key in ['_BaseMap','_MainTex'] and v.m_Texture.m_PathID and not v.m_Texture.m_FileID:
                            tex=v.m_Texture.read().m_Name
                    if tex:break
                if not mesh.m_Name.startswith(('Shard','Wire_')) and not (i==5 and len(pieces)>=7):
                    pieces.append((mesh,tex,t.object_reader.path_id))
        for c in t.m_Children:walk(c.read())
    walk(root.read())
    frames=[];faces=[];colors=[]
    sizes=np.sqrt([m.m_VertexData.m_VertexCount for m,_,_ in pieces])
    budgets=sizes*320/sizes.sum()
    if i==11:budgets=np.array([820,100])
    for (m,tex,id),budget in zip(pieces,budgets):
        _,_,v,tri,col=reduce(m,tex,max(16,int(budget)),weld=True)
        if not len(tri):continue
        if i in (7,14):
            col[:]=[65,242,160] if i==7 else [201,125,255]
            if m.m_Name!='Liquid':col[:]=[172,191,197]
        if i==6:
            col[:]=[159,172,184]
            col[abs(v[tri].mean(1)[:,1])<.095]=[174,88,49]
        if i in (4,5,11):
            col=np.clip(col.astype(float)*1.3+35,0,255)
        if i==11 and m.m_Name=='ShockHelmBase':
            col=np.clip(col+60,0,255)
        frames.append(v@pose(id)[:,:3,:].transpose(0,2,1));faces.append(tri);colors.append(col)
    pts=np.concatenate(frames,axis=1)
    if i in (7,14,6,11):
        # Inventory pose comes from the prefab, before the use animation begins.
        default=world({},1,root.m_PathID)
        base=[]
        for (m,tex,id),budget in zip(pieces,budgets):
            _,_,v,tri,_=reduce(m,tex,max(16,int(budget)),weld=True)
            if len(tri):base.append(v@default(id)[0,:3,:].T)
        pts=np.concatenate([np.vstack(base)[None],pts])
    bbox=pts[0].min(0),pts[0].max(0)
    pts=(pts-(bbox[0]+bbox[1])*.5)/np.ptp(pts[0],axis=0).max()
    if np.max(abs(pts-pts[0]))<.001:pts=pts[:1]
    if i in (6,7,14,11):
        centers=(pts.max(1)+pts.min(1))*.5
        pts-=centers[:,None,:]*.94
    print(i,len(pts[0]),sum(map(len,faces)),round(abs(pts).max(),2))
    return pts,faces,colors,list(map(lambda v:v.shape[1],frames))

def prop(name,tex,target):
    _,_,v,tri,col=reduce(bank['Mesh'][name].read(),tex,target,weld=not name.startswith('Pill_'))
    p=v[:,:3]
    p=(p-(p.min(0)+p.max(0))*.5)/np.ptp(p,axis=0).max()
    if name in ('Pill_Long','Pill_Circle'):p=p[:,[0,2,1]]
    return p[None],[tri],[col],[len(v)]

def encode(model):
    poses,tris,colors,lens=model
    tri=np.vstack([t+off for t,off in zip(tris,np.cumsum([0]+lens))])
    rgb=np.vstack(colors).astype(np.uint16)
    col=(rgb[:,0]>>3)<<11|(rgb[:,1]>>2)<<5|(rgb[:,2]>>3)
    assert tri.max()<poses.shape[1]<=1400 and len(tri)<=2700 and np.isfinite(poses).all()
    return np.column_stack([tri,col]).astype('<u2').tobytes(),np.clip(np.round(poses*4096),-32767,32767).astype('<i2')

if __name__=='__main__':
    bank=assets();f=bank['Mesh']['Fullbody'].assets_file
    models=[encode(patient())]
    for name in ['Pill_Capsule','Pill_Circle','Pill_Long']:
        models.append(encode(prop(name,'pills_T_Pills_AlbedoTransparency',108)))
    models.extend(encode(item(i)) for i in range(15))
    models.append(encode(prop('Coin','Coin_T_Coin_AlbedoTransparency 1',140)))
    models.append(encode(prop('Table','Table_T_Table_AlbedoTransparency',220)))
    models.append(encode(prop('Item_Tray','Itemdispenser_T_Item_Dispenser_AlbedoTransparency',160)))
    for name,tex,target in [
        ('Item_Holder_Tray','Table_T_Table',144),('ComputerBase','StartComputer_T_StartComputer',460),
        ('Base_Pill_Dispense','PilldispsenerTexturing_T_PillMachine',180),
        ('VitalsMachine_Base','VitalsMachine_T_VitalsMachine',230),
        ('IV_Drip1','Plane_T_Steel',180),('Bloodbag','Plane_T_plastic',96),
        ('HeartMachine_Base','HeartMachine_T_HeartMachine',260),('Reroll_handle','Itemdispenser_T_Item_Dispenser',76),
        ('Death_Bed','Plane_T_Steel',220),('Blanket','Clothes_T_Clothes_Dirty',186),
        ('Tag','DeathTag_t_dEATHtAG',66),('Camera','StartComputer_T_StartComputer',120)]:
        models.append(encode(prop(name,tex+'_AlbedoTransparency',target)))
    for name in ['Pill_Capsule','Pill_Circle','Pill_Long']:
        models.append(encode(prop(name,'pills_T_Deadly_Pills_AlbedoTransparency',108)))
    buf=bytearray(512)
    for i,(tri,pts) in enumerate(models):
        struct.pack_into('<IHHHH',buf,12*i,len(buf),pts.shape[1],len(tri)//8,len(pts),0)
        buf+=tri+pts.tobytes()
    (dest/'models.bin').write_bytes(buf)
    print(len(models),'models',len(buf),'bytes',sum(len(t)+v[0].nbytes for t,v in models),'resident')
