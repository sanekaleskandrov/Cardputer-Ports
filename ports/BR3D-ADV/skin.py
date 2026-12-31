"""Bake skeletal motion to quantized model-space vertices; no 2D frames."""
import struct
import numpy as np
from scipy.spatial.transform import Rotation,Slerp
from assets import work

def skeleton(scene,obj):
    rescue=obj=='rescue'
    i,index,seconds=(355,131,3.47) if rescue else (1262,1246,11.5)
    _,base,bones=scene.nodes[i]
    time=np.linspace(0,seconds,106 if rescue else 346)
    keys={}
    for action in (index-1,index):
      a=scene.resource(action)
      for k,path in a.items():
        if not k.endswith('/path'):continue
        prefix=k[:-4]
        kind=a[prefix+'type']
        rot=kind=='rotation_3d'
        if not rot and kind!='position_3d':continue
        points=np.array(a[prefix+'keys']).reshape(-1,6 if rot else 5)
        if not len(points):continue
        t,y=points[:,0],points[:,2:]
        if rot:
            data=Slerp(t,Rotation.from_quat(y))(time.clip(t[0],t[-1])).as_matrix() if len(t)>1 else Rotation.from_quat(y[0]).as_matrix()
        else:data=np.stack([np.interp(time,t,u) for u in y.T],axis=-1)
        key=path.split(':')[-1],rot
        if action==index and key in keys:
            data=np.broadcast_to(data,(len(time),3,3) if rot else (len(time),3)).copy()
            data[0]=keys[key][0] if keys[key].ndim==data.ndim else keys[key]
        keys[key]=data
    result={}
    by_index=[]
    while (prefix:='bones/%d/'%len(by_index))+'name' in bones:
        name=bones[prefix+'name']
        parent=bones[prefix+'parent']
        local=np.tile(np.eye(4),(len(time),1,1))
        local[:,:3,3]=keys.get((name,False),bones[prefix+'position'])
        local[:,:3,:3]=keys.get((name,True),Rotation.from_quat(bones[prefix+'rotation']).as_matrix())*bones[prefix+'scale']
        world=(base if parent==0xffffffff else by_index[parent])@local
        result[name]=world
        by_index.append(world)
    return result

def bake_skin(scene,obj,source,group,tex):
    bones=skeleton(scene,obj)
    with next(work.glob(obj+'*.skin')).open('rb') as f:
        def count():return struct.unpack('<I',f.read(4))[0]
        skin=[]
        for _ in range(count()):
            name=f.read(count()).decode()
            raw=np.frombuffer(f.read(48),'<f4').reshape(4,3)
            bind=np.eye(4);bind[:3,3]=raw[0];bind[:3,:3]=raw[1:].T
            skin.append(bones[name]@bind)
        n=count()
        xyz=np.frombuffer(f.read(n*12),'<f4').reshape(n,3)
        ix=np.frombuffer(f.read(n*16),'<i4').reshape(n,4)
        weights=np.frombuffer(f.read(n*16),'<f4').reshape(n,4)
        assert not f.read(1)
    _,_,_,_,uv,tri=next(p for p in source(obj) if p[0]=='smoking dude_mesh')
    skin=np.stack(skin,axis=1)
    def frames(ids):
        x=np.column_stack([xyz[ids],np.ones(len(ids))])
        m=sum(skin[:,ix[ids,j],:3]*weights[ids,j][None,:,None,None] for j in range(4))
        return (m@x[None,:,:,None])[...,0]
    # Skin each joint-weighted point once. The jacket, jeans, head and hands
    # share positions, but not UVs: preserve every island and all 560 faces.
    _,ids,joint=np.unique(np.c_[xyz,weights,ix],axis=0,return_index=True,return_inverse=True)
    joint=joint.ravel()
    assert len(ids)<=480
    pos=frames(ids)
    uv=uv%1
    assert np.ptp(uv[tri],axis=1).max()<.5
    _,corners,indices=np.unique(np.c_[joint,(uv*255).round()],axis=0,return_index=True,return_inverse=True)
    tri=indices.ravel()[tri]
    points=joint[corners]
    # Light from the camera side in the scene's representative pose, not
    # from the armature's untransformed bind-pose normals.
    v=pos[39 if obj=='rescue' else 70,points]
    a,b,c=v[tri].transpose(1,0,2)
    face=np.cross(c-a,b-a)
    norm=np.zeros_like(v)
    for j in range(3):np.add.at(norm,tri[:,j],face)
    norm/=np.maximum(1e-8,np.linalg.norm(norm,axis=1,keepdims=True))
    light=np.array([-168,3,9]) if obj=='rescue' else np.array([-110,8,0])
    direction=light-v
    direction/=np.maximum(1e-8,np.linalg.norm(direction,axis=1,keepdims=True))
    shade=.60+.47*np.maximum(0,(direction*norm).sum(1))
    lo=pos.min((0,1));span=pos.max((0,1))-lo
    print(obj,len(ids),'joints/vertices,',len(corners),'UV corners,',len(tri),'triangles')
    uv=uv[corners]
    head=(uv[:,0]<.36)&(uv[:,1]>.62)
    is_head=head[tri].all(1)
    assert np.array_equal(is_head,head[tri].any(1))
    parts=[]
    for face,material in [(False,'smoking dude12_smoker dude.png'),(True,'@face')]:
        used,local=np.unique(tri[is_head==face],return_inverse=True)
        coords=uv[used]
        if face:coords=(coords-[.04,.625])/[.30,.35]
        parts.append((tex(material,64),points[used],shade[used]*(.70 if face else 1),coords,local.reshape(-1,3)))
    group(obj,parts,bounds=(lo,span))
    output=np.zeros((len(pos),1536),dtype='u1')
    output[:,:3*len(ids)]=np.round((pos-lo)*255/span).reshape(len(pos),-1)
    if obj=='rescue':
        for j,k in enumerate(['defib device_left','defib device_right']):
            xf=bones[k][:,:3,[3,0,1,2]].transpose(0,2,1).astype('<f4')
            output[:,1440+j*48:1488+j*48]=xf.copy().view('u1').reshape(len(pos),48)
    else:
        xf=bones['smoking dude_cigarette'][:,:3,[3,0,1,2]].transpose(0,2,1).astype('<f4')
        output[:,1440:1488]=xf.copy().view('u1').reshape(len(pos),48)
    return output.tobytes()
