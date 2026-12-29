"""Repack the supplied S13 meshes, UV0 and driving pose for the software renderer."""
from assets import MeshHandler, np
from PIL import Image, ImageFilter

def matrix(p):
    t=p.read()
    q=t.m_LocalRotation
    x,y,z,w=q.x,q.y,q.z,q.w
    s=t.m_LocalScale
    m=np.eye(4)
    m[:3,:3]=np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],
                       [2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],
                       [2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])*[s.x,s.y,s.z]
    u=t.m_LocalPosition
    m[:3,3]=u.x,u.y,u.z
    return matrix(t.m_Father)@m if t.m_Father else m

def pose(apk,h,obj):
    src=apk.resources['car/nissan silvia s13'].deref().assets_file.name
    skin=next(s for s in (o.read() for o in apk.objects(src,'SkinnedMeshRenderer'))
              if s.m_Mesh.deref().peek_name()=='MAN')
    bones=[]
    for bone,bind in zip(skin.m_Bones,obj.m_BindPose):
        bones.append(matrix(bone)@np.array([[getattr(bind,f'e{i}{j}') for j in range(4)] for i in range(4)]))
    v=np.asarray(h.m_Vertices)
    wt=np.asarray(h.m_BoneWeights)
    m=(np.asarray(bones)[np.asarray(h.m_BoneIndices)]*wt[:,:,None,None]).sum(1)
    v=(m[:,:3,:3]@v[:,:,None])[:,:,0]+m[:,:3,3]
    # The prefab is in its standing pose. Rotate the weighted arm vertices
    # forward about the shoulders and bend the elbows towards the wheel.
    idx=np.asarray(h.m_BoneIndices)
    for side,first in [(-1,6),(1,10)]:
        arm=(wt*((idx>=first)&(idx<=first+2))).sum(1)
        u=side*(v[:,0]+.4)-.124
        bend=np.clip(u/.24,0,1)
        target=np.column_stack([-.4+side*(.124+.055*bend-v[:,2]-.03),
                                v[:,1]-.12*bend+.22*np.maximum(0,u-.24),u-.03])
        v+=(target-v)*arm[:,None]
    v[:,1]-=.445
    v[:,2]-=.18
    head=v[idx[:,0]==4]
    print('Helmet',head.min(0).round(3),head.max(0).round(3))
    return v

def export(apk,table,out,pack):
    textures={}
    meshes={}
    for file in apk.files.values():
        for o in file.objects.values():
            if o.type.name=='Texture2D' and o.peek_name() in ('S13-BASIC','S13-FRAME','S13-GLASS','STIG-AO2','interior AO',
                                                             'Miata-Na-Body','MIATA-NA-FRAME512','Miata-Na-GLASS'):
                textures[o.peek_name()]=o.read().image
            if o.type.name=='Mesh' and (o.peek_name().startswith(('S13_','NA_')) or o.peek_name() in ('MAN','SEAT_1')):
                meshes[o.peek_name()]=o
    def atlas(name,im,size):
        # Median cut spends the whole palette on the dark dash and loses
        # bright brake lights, turn signals and the visor. Cover the gamut.
        im=im.resize((size,size),Image.Resampling.LANCZOS).quantize(16,method=Image.Quantize.MAXCOVERAGE,kmeans=2)
        p=np.array(im)
        table('uint8_t',name+'Tex',p[:,::2]|(p[:,1::2]<<4))
        table('uint16_t',name+'Pal',pack(np.array(im.getpalette()[:48]).reshape(-1,3)))
    basic=textures['S13-BASIC'].convert('RGB').filter(ImageFilter.MinFilter(5))
    atlas('body',basic,128)
    atlas('trim',textures['S13-FRAME'].convert('RGB'),128)
    atlas('suit',textures['STIG-AO2'].convert('RGB'),64)
    atlas('naBody',textures['Miata-Na-Body'].convert('RGB').filter(ImageFilter.MinFilter(5)),64)
    atlas('naFrame',textures['MIATA-NA-FRAME512'].convert('RGB'),64)
    p=np.asarray(textures['Miata-Na-GLASS'].getchannel('A').resize((64,64),Image.Resampling.LANCZOS))>>6
    table('uint8_t','naGlass',p[:,::4]|(p[:,1::4]<<2)|(p[:,2::4]<<4)|(p[:,3::4]<<6))
    mask=textures['S13-GLASS'].getchannel('A').resize((128,128),Image.Resampling.LANCZOS)
    p=np.asarray(mask)>>6
    table('uint8_t','glazing',p[:,::4]|(p[:,1::4]<<2)|(p[:,2::4]<<4)|(p[:,3::4]<<6))
    batches=[]
    def part(name,material,offset=(0,0,0)):
        obj=meshes[name if name in ('MAN','SEAT_1') or name.startswith('NA_') else 'S13_'+name].read()
        h=MeshHandler(obj);h.process()
        tri=np.array([t for g in h.get_triangles() for t in g])
        v=np.asarray(h.m_Vertices)[:,[0,2,1]]*[1,1,-1]
        if name=='EXHAUST_1':v=np.asarray(h.m_Vertices)*[1,-1,-1]
        if name=='MAN':v=pose(apk,h,obj)
        v+=offset
        uv=np.asarray(h.m_UV0)*[1,-1]+[0,1]
        if name in ('FRAME','NA_FRAME'):
            tri=tri[v[tri,1].max(1)>.55]
        if name in ('MAN','SEAT_1'):
            tri=tri[v[tri,1].max(1)>.64]
        if name=='SEAT_1':
            # The seat uses the interior AO sheet. Bake its shading into the face byte.
            ao=np.asarray(textures['interior AO'].convert('L'))
            xy=(uv[tri].mean(1)*len(ao)).astype(int)%len(ao)
            shade=ao[xy[:,1],xy[:,0]]/255.
        else:shade=1.
        n=np.cross(v[tri[:,1]]-v[tri[:,0]],v[tri[:,2]]-v[tri[:,0]])
        n/=np.maximum(.00001,np.linalg.norm(n,axis=1,keepdims=True))
        light=(.74+.26*abs(n[:,1])+.065*n[:,0]-.055*n[:,2])*shade
        if material in ('LAMP','LENS','WIN','STOP','REVERSE','HEADON','HEADOFF'):light[:]=1.
        if name=='MAN':light=np.minimum(1,light*1.14)
        q=np.rint(v*4096).astype(int)
        assert abs(q).max()<32768
        tex=np.clip(np.rint(uv*255),0,255).astype(int)
        data=np.column_stack([q,tex[:,0]+256*tex[:,1]])
        for start in range(0,len(tri),180):
            ids=tri[start:start+180]
            pts,idx=np.unique(data[ids].reshape(-1,4),axis=0,return_inverse=True)
            assert len(pts)<=420
            idx=idx.reshape(-1,3)
            shade=np.clip(np.rint(light[start:start+len(ids)]*32),0,32).astype(int)
            if len(pts)>256:
                # Split the rare UV-heavy submesh again to keep 8-bit indices.
                for j in range(0,len(ids),80):
                    sub,inv=np.unique(idx[j:j+80],return_inverse=True)
                    batches.append((material,pts[sub],np.column_stack([inv.reshape(-1,3),shade[j:j+80]])))
            else:batches.append((material,pts,np.column_stack([idx,shade])))
    for name in ('BODY_MAIN','BODY_TRUNK_DOOR','BODY_FRONT_BUMPER','BODY_REAR_BUMPER',
                 'BODY_FENDER_L','BODY_FENDER_R','BODY_HOOD','BODY_MIRROR_1','SPOILER_STOCK'):
        part(name,'STOCK_WING' if name=='SPOILER_STOCK' else 'PAINT')
    for name in ('FRAME_DOOR','FRAME','FRAME_DASHBOARD','EXHAUST_1'):
        part(name,'TRIM')
    part('LIGHT_HEAD_2_L_ON','HEADON')
    part('LIGHT_HEAD_2_L','HEADOFF')
    for name in ('LIGHT_FOG','LIGHT_TAIL_SIG_OFF','LIGHT_TAIL_REVERSE_OFF'):
        part(name,'LAMP')
    for name in ('LIGHT_TAIL_BRAKE_OFF','LIGHT_TAIL_BRAKE_ON','LIGHT_TAIL_REVERSE_ON'):
        part(name,{'LIGHT_TAIL_BRAKE_OFF':'UNLIT','LIGHT_TAIL_BRAKE_ON':'STOP','LIGHT_TAIL_REVERSE_ON':'REVERSE'}[name])
    for name in ('GLASS_HEADLIGHT_L','GLASS_HEADLIGHT_R','LIGHT_TAIL_GLASS'):
        part(name,'LENS')
    print('#define NA_BEGIN',len(batches),file=out)
    for name in ('BODY','BODY_TRUNKDOOR','BODY_FRONT_BUMPER','BODY_REAR_BUMPER','BODY_FENDER_FL',
                 'BODY_FENDER_FR','BODY_HOOD_STOCK','BODY_MIRROR_1'):
        part('NA_'+name,'PAINT')
    for name in ('FRAME','FRAME_DOOR','FRAME_SIGNAL_LIGHT','FRAME_TAILLIGHT_STOCK'):
        part('NA_'+name,'NA_REAR' if 'TAIL' in name else 'TRIM')
    for suffix,x in [('L',-.501),('R',.501)]:
        part('NA_BODY_HEADLIGHT_'+suffix,'PAINT',(x,.77,1.29))
        part('NA_FRAME_HEADLIGHT_'+suffix,'TRIM',(x,.77,1.29))
    print('#define INTERIOR_BEGIN',len(batches),file=out)
    for x in (-.4,.4):part('SEAT_1','SEAT',(x,0,-.08))
    part('MAN','DRIVER')
    print('#define GLASS_BEGIN',len(batches),file=out)
    for name in ('GLASS','GLASS_001','GLASS_002','GLASS_003'):part(name,'WIN')
    print('#define NA_GLASS_BEGIN',len(batches),file=out)
    part('NA_GLASS','WIN')
    vertices=np.concatenate([v for _,v,t in batches])
    table('int16_t','autoV',vertices.astype(np.int16))
    table('uint8_t','autoT',np.concatenate([t for _,v,t in batches]))
    print('static const struct Batch {uint16_t nv,nt,mat;} parts[]={',file=out)
    for mat,v,t in batches:
        print('{%d,%d,%s},'%(len(v),len(t),mat),file=out)
    print('};',file=out)
    print('S13 + Miata',len(vertices),'vertices',sum(len(t) for _,v,t in batches),'faces')
