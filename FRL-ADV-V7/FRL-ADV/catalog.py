"""Build 217: a seekable garage pack. Keep Unity resources with the same path separate."""
from assets import Package,MeshHandler,np,re,struct,os,Path,root,json,Counter
from silvia import matrix,pose
from PIL import Image,ImageFilter
import fast_simplification as fs
from functools import lru_cache
import zlib

work=Path(os.environ['TEMP'])/'opencode/frl-build'
# Label, prefab, default suit, default engine
models=[
 ('SILVIA S13','nissan silvia s13','s13 default suit','ca18'),
 ('MIATA NA','miata','miata-stock','bp'),
 ('GT86','toyota gt86','gt86 default suit','fa20'),
 ('ALTEZZA','altezza','altezza defualt','3sge'),
 ('E30','e30','e30 stock','s14'),('AE86','ae86','ae86 stock','4age'),
 ('JZX100 MK2','jzx100mkii','jzx100mkii stock','1jz'),
 ('JZX CHASER','jzx100chaser','jzx100chaser stock','1jz'),
 ('FC3S','fc3s','fc3s default','13b'),('FC3SC','fc3sc','fc3sc default','13b'),
 ('FC3S HERT','fc3s-hert','fc3s-hert','13b-hert'),
 ('S14 ZENKI','nissan silvia s14','s14 zenki kit','sr20red'),
 ('S14 KOUKI','nissan silvia s14','s14 kouki kit','sr20black'),
 ('180SX','nissan 180sx','180sx default suit','ca18'),
 ('R32 2D','r32-2d','r32 2d default','rb25'),('R32 4D','r32-4d','r32 4d default','rb25'),
 ('R32 REALIZE','r32-realize','r32 4d realize','rb25-realize'),
 ('R32 ABOMOON','r32-abomoon','r32 4d abomoon','rb25-abomoon'),
 ('SILVIA S15','nissan silvia s15','s15-stock','sr20black'),
 ('JAKE S14','jake-s14','s14 jake','sr20black jake'),
 ('FD3S','fd3s','fd3s default','13b-rew'),('2105','2105','2105 stock','2105'),
 ('KPGC','kpgc','kpgc stock','s20'),('E36','e36','e36 stock','s50')]
SLOTS=44
car_ids='S13 MIATA GT86 ALTEZZA E30 AE86 JZX100MKII JZX100CHASER FC3S FC3SC FC3S-HERT S14ZENKI S14KOUKI 180SX R32-2D R32-4D R32-REALIZE R32-ABOMOON S15 S14JAKE FD3S 2105 KPGC E36'.split()
def price(d,pos):
    cash,gold=struct.unpack_from('<II',d,pos)
    assert cash<32768 and gold<32768 and not (cash and gold),(cash,gold)
    return 32768+gold if gold else cash

def engine_info(d):
    def string(pos):
        n=struct.unpack_from('<I',d,pos)[0]
        return d[pos+4:pos+4+n].decode(),pos+4+((n+3)&~3)
    _,pos=string(28)
    _,pos=string(pos)
    cost=price(d,pos)
    m=next(re.finditer(rb'_Engines/[\w-]+\.prefab',d,re.I))
    pos=(m.end()+3)&~3
    cars=[]
    for i in range(struct.unpack_from('<I',d,pos)[0]):
        car,pos=string(pos+4 if not i else pos)
        cars.append(car.upper())
    assert struct.unpack_from('<f',d,pos+12)[0]==1000
    pos+=40+28*struct.unpack_from('<I',d,pos+24)[0]
    levels=bytearray()
    for stride,field in ((20,12),(16,0),(20,16),(20,12)):
        assert struct.unpack_from('<I',d,pos)[0]==6
        pos+=4
        for i in range(6):
            gain=struct.unpack_from('<f',d,pos+8)[0]
            extra=struct.unpack_from('<f',d,pos+field)[0] if field else 0
            levels+=struct.pack('<HHH',price(d,pos),round(gain),round(extra))
            pos+=stride
    intake={}
    for m in re.finditer(rb'_Engines/[\w-]+\.prefab',d[pos:],re.I):
        start=pos+((m.end()+3)&~3)
        turbo,add,percent=struct.unpack_from('<Iff',d,start)
        name=m[0][:-7].decode().lower()
        intake[name]=(price(d,start+12),turbo,round(add),round(percent))
    assert len(intake)==struct.unpack_from('<I',d,pos)[0]
    return cars,cost,bytes(levels),intake
def paths(d):
    return [m[0][:-7].decode().lower() for m in re.finditer(rb'[\w. -]+/(?:[\w. -]+/)*[\w. -]+\.prefab',d,re.I)]
def rgb565(c):
    r,g,b=map(int,c[:3])
    return (r>>3)*2048+(g>>2)*32+(b>>3)
def rgba16(im):
    # Fit RGBA4444 colours in premultiplied space. A transparent background
    # must not consume entries just because its hidden RGB varies.
    p=np.asarray(im,dtype='i4').reshape(-1,4)
    q=(p+8)//17
    q[q[:,3]==0]=0
    ids,inv,freq=np.unique(q@[4096,256,16,1],return_inverse=True,return_counts=True)
    pal=np.stack([(ids//k)%16 for k in (4096,256,16,1)],1).astype('f')
    vec=pal.copy();vec[:,:3]*=vec[:,3:]/15;vec[:,3]*=1.45
    dist=np.full(len(ids),np.inf);centers=[];weight=freq**.71
    j=freq.argmax()
    for _ in range(16):
        centers.append(j)
        dist=np.minimum(dist,np.square(vec-vec[j]).sum(1));j=(dist*weight).argmax()
    centers=vec[centers]
    for _ in range(6):
        match=np.square(vec[:,None]-centers).sum(2).argmin(1)
        sums=np.zeros((16,4))
        np.add.at(sums,match,vec*freq[:,None])
        m=sums/np.maximum(1,np.bincount(match,weights=freq,minlength=16))[:,None]
        m[:,3]/=1.45;m[:,:3]*=15/np.maximum(.001,m[:,3:])
        colors=m.round().clip(0,15).astype('i4')
        centers=colors.astype('f');centers[:,:3]*=centers[:,3:]/15;centers[:,3]*=1.45
    match=np.square(vec[:,None]-centers).sum(2).argmin(1)
    return colors@[4096,256,16,1],match[inv.ravel()].astype('u1').reshape(im.height,im.width)

def indexed(im,size,alpha=False):
    im=im.convert('RGBA').resize((size,size),Image.Resampling.LANCZOS)
    if alpha:
        colors,p=rgba16(im)
    else:
        pic=im.convert('RGB').quantize(16,method=Image.Quantize.MAXCOVERAGE,kmeans=6)
        colors=list(map(rgb565,np.array(pic.getpalette()[:48]).reshape(-1,3)))
        p=np.asarray(pic)
    return struct.pack('<16H',*colors)+(p[:,::2]|(p[:,1::2]<<4)).tobytes()

def codebook(unique,freq,palette,count,rounds):
    """Frequency-aware seeding, followed by discrete Lloyd refinement."""
    vectors=palette[unique].reshape(len(unique),-1).astype('f')
    dist=np.full(len(unique),1e30);best=np.zeros(len(unique),'u1')
    weights=freq**.58
    centers=[freq.argmax()]
    for i in range(count):
        diff=vectors-vectors[centers[-1]]
        loss=np.einsum('ij,ij->i',diff,diff)
        best[loss<dist]=i;dist=np.minimum(dist,loss)
        centers.append((dist*weights).argmax())
    code=unique[centers[:-1]].copy()
    if len(unique)<=count:return code,best
    for _ in range(rounds):
        sums=np.zeros((count,vectors.shape[1]),'f')
        np.add.at(sums,best,vectors*freq[:,None])
        mean=(sums/np.maximum(1,np.bincount(best,weights=freq,minlength=count))[:,None]).reshape(count,-1,palette.shape[1])
        code=np.square(mean[:,:,None]-palette).sum(3).argmin(2).astype('u1')
        c=palette[code].reshape(count,-1).astype('f')
        scores=np.square(c).sum(1)[None]-2*np.einsum('ij,kj->ik',vectors,c)
        revised=scores.argmin(1).astype('u1')
        if np.array_equal(revised,best):break
        best=revised
    return code,best

def decal(im):
    """Choose the least distorted representation at the same 544-byte budget."""
    def premul(p):
        p=p.astype('f')
        p[...,:3]*=p[...,3:]/255
        p[...,3]*=1.4
        return p
    target=premul(np.asarray(im.resize((96,96),Image.Resampling.LANCZOS)))
    best=(float('inf'),0,None)
    for size,count in ((32,0),(48,46),(60,16),(64,32)):
        blob=indexed(im,size,True)
        p=np.frombuffer(blob,'<u2',16).astype('i')
        rgba=premul(np.stack([(p//k)%16 for k in (4096,256,16,1)],1)*17)
        b=np.frombuffer(blob,'u1',offset=32)
        image=np.stack([b&15,b>>4],1).reshape(size,size)
        if count:
            d=2 if size==60 else 4
            n=size//d
            blocks=image.reshape(n,d,n,d).transpose(0,2,1,3).reshape(-1,d*d)
            unique,ids,freq=np.unique(blocks,axis=0,return_inverse=True,return_counts=True)
            code,idx=codebook(unique,freq,rgba,count,7)
            tiles=idx[ids.ravel()]
            refs=(tiles[::2]|(tiles[1::2]<<4)) if size==60 else tiles
            blob=(blob[:32]+(code[:,::2]|(code[:,1::2]<<4)).tobytes()+refs.tobytes()).ljust(544,b'\0')
            image=code[tiles].reshape(n,n,d,d).transpose(0,2,1,3).reshape(size,size)
        assert len(blob)==544
        coord=((np.arange(96)+.5)*size/96).astype(int)
        err=np.mean(np.square(target-rgba[image[coord[:,None],coord]]))
        if err<=best[0]:best=(err,size,blob)
    return best[1:]

def sheet(im,alpha=False,small=False):
    """4x4 VQ. The 128px variant occupies the old 64px texture's 2080 bytes."""
    n,count=(32,128) if small else (64,256)
    im=im.convert('RGBA' if alpha else 'RGB').resize((4*n,4*n),Image.Resampling.LANCZOS)
    if not alpha:im=im.filter(ImageFilter.UnsharpMask(.95,115,2))
    blob=indexed(im,4*n,alpha)
    b=np.frombuffer(blob,'u1',offset=32)
    a=np.stack([b&15,b>>4],1).reshape(n,4,n,4).transpose(0,2,1,3).reshape(-1,16)
    unique,ids,freq=np.unique(a,axis=0,return_inverse=True,return_counts=True)
    p=np.frombuffer(blob,'<u2',count=16).astype('f')
    if alpha:
        rgba=np.stack([(p//k)%16 for k in (4096,256,16,1)],1)
        rgba[:,:3]*=rgba[:,3:]/15
        rgba[:,3]*=2
    else:rgba=np.stack([p//2048,(p//32)%64*.5,p%32],1)
    code,best=codebook(unique,freq,rgba,count,8)
    data=blob[:32]+(code[:,::2]|(code[:,1::2]<<4)).tobytes()+best[ids].tobytes()
    assert len(data)==(2080 if small else 6176)
    return data

def atlas(ref,alpha=False):
    im=ref.read().image
    if not alpha:
        # Thin panel lines disappear when a 1024px body is reduced to 256px.
        rgb=im.convert('RGB')
        if np.asarray(rgb.resize((32,32))).mean()>205:
            im=Image.blend(rgb,rgb.filter(ImageFilter.MinFilter(3)),.40)
        else:
            # Separate the very dark dashboard materials before quantization.
            im=rgb.point([round(255*(i/255)**.8) for i in range(256)]*3)
    return sheet(im,alpha)

def walk(p,active=True):
    g=p.read();t=g.m_Component[0].component
    active=active and g.m_IsActive
    info={x.component.type.name:x.component for x in g.m_Component}
    mesh=info['MeshFilter'].read().m_Mesh if 'MeshFilter' in info else None
    tex=None;col=None
    if mesh and 'MeshRenderer' in info:
        ms=info['MeshRenderer'].read().m_Materials
        if ms and ms[0]:
            props=ms[0].read().m_SavedProperties
            main=dict(props.m_TexEnvs).get('_MainTex')
            if main and main.m_Texture:tex=main.m_Texture
            c=dict(props.m_Colors).get('_Color')
            if c:col=np.clip(np.array([c.r,c.g,c.b])*255,0,255)
    yield g.m_Name,matrix(t),active,mesh,tex,col
    for child in t.read().m_Children:yield from walk(child.read().m_GameObject,active)

def unpack(mesh,m):
    h=MeshHandler(mesh.read());h.process()
    if h.m_IndexBuffer is None:return
    tri=np.array([f for group in h.get_triangles() for f in group],dtype=np.int32)
    if not len(tri):return
    v=np.asarray(h.m_Vertices)@m[:3,:3].T+m[:3,3]
    uv=np.asarray(h.m_UV0)*[1,-1]+[0,1] if h.m_UV0 is not None else np.zeros((len(v),2))
    return v,tri,uv

def batch(v,tri,uv,mat,base,limit,motion=None):
    if not len(tri):return b''
    if len(tri)>limit:
        # Collapse welded positions; transfer UVs back at the closest source vertex.
        pts,inv=np.unique(v.round(5),axis=0,return_inverse=True)
        vv,tt=fs.simplify(pts,inv.ravel()[tri].astype(np.int32),target_count=limit)
        if len(tt):
            ids=np.concatenate([np.argmin(((group[:,None]-v)**2).sum(2),axis=1)
                                for group in np.array_split(vv,1+len(vv)//64)])
            if mat<14:
                # Welding removes duplicates at UV seams. Restore the UV on
                # the side of the seam belonging to this face, per corner.
                src=ids[tt].copy()
                welded=inv.ravel()
                for j in np.flatnonzero(np.bincount(welded)>1):
                    options=np.flatnonzero(welded==j)
                    if np.ptp(uv[options],axis=0).max()<.035:continue
                    faces,corner=np.where(welded[src]==j)
                    if not len(faces):continue
                    a=uv[src[faces,(corner+1)%3]]
                    b=uv[src[faces,(corner+2)%3]]
                    cost=np.square(uv[options][None]-(a+b)[:,None]*.5).sum(2)
                    src[faces,corner]=options[cost.argmin(1)]
                v=vv[tt].reshape(-1,3);uv=uv[src.ravel()]
                tri=np.arange(len(v)).reshape(-1,3)
            else:v,tri,uv=vv,tt,uv[ids]
    a,b,c=v[tri].transpose(1,0,2)
    n=np.cross(b-a,c-a);n/=np.maximum(.00001,np.linalg.norm(n,axis=1,keepdims=True))
    light=.73+.26*abs(n[:,1])+.065*n[:,0]-.055*n[:,2]
    if mat in (2,3,4,5,8,9,10,11,12):light[:]=1
    if mat==7:light*=1.14
    if mat>=14:light=.44+.49*abs(n[:,2])+.14*n[:,0]+.12*n[:,1]
    q=np.rint(v*320).astype(np.int32)+[1024,180,1024]
    x,y,z=np.clip(q,0,[2047,1023,2047]).T
    xyz=x+(y<<11)+(z<<21)
    u,w=np.clip(np.rint(uv*256),0,255).astype(int).T
    if mat>=14:u[:]=w[:]=0
    data=np.column_stack([xyz&65535,xyz>>16,u+256*w]).astype('<u2')
    buf=bytearray()
    def emit(i,j):
        pts,ids,inv=np.unique(data[tri[i:j]].reshape(-1,3),axis=0,return_index=True,return_inverse=True)
        if len(pts)>255:
            emit(i,(i+j)//2);emit((i+j)//2,j);return
        buf.extend(struct.pack('<BBBBH',mat,len(pts),j-i,0,base))
        buf.extend(pts.tobytes())
        if motion is not None:
            motion[1].extend(motion[0][tri[i:j].ravel()[ids]].tobytes())
        buf.extend(np.column_stack([inv.reshape(-1,3),np.clip(np.rint(light[i:j]*32),1,32)]).astype('u1').tobytes())
    for i in range(0,len(tri),200):emit(i,min(len(tri),i+200))
    return bytes(buf)

def skin_frame(r,h,clip,time):
    def at(curve,attrs):
        keys=curve.curve.m_Curve
        return np.array([np.interp(time,[k.time for k in keys],[getattr(k.value,a) for k in keys]) for a in attrs])
    rotations={q.path:at(q,'xyzw') for q in clip.m_RotationCurves}
    positions={q.path:at(q,'xyz') for q in clip.m_PositionCurves}
    scales={q.path:at(q,'xyz') for q in clip.m_ScaleCurves}
    world={'':np.eye(4)}; bones={}
    for path in sorted(rotations,key=len):
        q=rotations[path]
        x,y,z,w=q/np.linalg.norm(q)
        m=np.eye(4)
        m[:3,:3]=np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],
                            [2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],
                            [2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])*scales[path]
        m[:3,3]=positions[path]
        parent,_,bone=path.rpartition('/')
        bones[bone]=world[path]=world[parent]@m
    matrices=[]
    for bone,bind in zip(r.m_Bones,r.m_Mesh.read().m_BindPose):
        matrices.append(bones[bone.read().m_GameObject.read().m_Name]@
                        np.array([[getattr(bind,f'e{i}{j}') for j in range(4)] for i in range(4)]))
    m=(np.asarray(matrices)[np.asarray(h.m_BoneIndices)]*np.asarray(h.m_BoneWeights)[:,:,None,None]).sum(1)
    return (m[:,:3,:3]@np.asarray(h.m_Vertices)[:,:,None])[:,:,0]+m[:,:3,3]

def actors(apk):
    clips={o.peek_name():o.read() for f in apk.files.values() for o in f.objects.values()
           if o.type.name=='AnimationClip' and o.peek_name() in ('STAND1','STAND2','STAND3','_idle')}
    skins={}
    for o in apk.objects('level1','SkinnedMeshRenderer'):
        r=o.read()
        skins[r.m_Mesh.deref().peek_name()]=r
    out=b'';motion=bytearray()
    for name in ('dogmesh','MAN'):
        r=skins[name]
        h=MeshHandler(r.m_Mesh.read());h.process()
        t=np.array(h.get_triangles()[0]);uv=np.array(h.m_UV0)*[1,-1]+[0,1]
        if name=='dogmesh':
            tex=dict(r.m_Materials[0].read().m_SavedProperties.m_TexEnvs)['_MainTex'].m_Texture.read().image
            out=sheet(tex,small=True)
            clip=clips['_idle'];times=(.033,.088,.15)
            angle=-.55;size=.81
            pos=(1.78,.016,.04)
            mat=6
        else:
            clip=clips['STAND1'];times=(.033,.28,.53)
            angle=-.78;size=2.06
            pos=(1.21,.012,.88)
            mat=7
        s,c=np.sin(angle),np.cos(angle)
        if mat==7:
            # Keep the feet planted in STAND1. Blend the upper-body poses.
            import copy
            frames=[]
            for other in ('STAND1','STAND2','STAND3'):
                poseclip=copy.copy(clip)
                rotations={q.path:q for q in clips[other].m_RotationCurves}
                poseclip.m_RotationCurves=[rotations[q.path] if q.path.endswith(('/head','/neck','/chest')) else q for q in clip.m_RotationCurves]
                frames.append(skin_frame(r,h,poseclip,.78))
            frames=np.stack(frames)
        else:frames=np.stack([skin_frame(r,h,clip,time) for time in times])
        frames*=size/np.ptp(frames[0,:,1])
        frames[:,:,1]-=frames[0,:,1].min()
        frames=frames@np.array([[c,0,-s],[0,1,0],[s,0,c]])+pos
        delta=np.rint((frames[1:]-frames[0])*320).clip(-127,127).astype('i1').transpose(1,0,2)
        print(name,frames[0].min(0),frames[0].max(0),delta.min(),delta.max())
        out+=batch(frames[0],t,uv,mat,0,len(t),(delta,motion))
    assert len(out)+len(motion)<=20480
    return out+motion,len(out)

def main(apk,ui=b''):
    entries=next(apk.objects('globalgamemanagers','ResourceManager')).read().m_Container
    def objects(kind):return {k[5:]:p for k,p in entries if k.startswith('part/') and p.type.name==kind}
    pref=objects('GameObject');pictures=objects('Texture2D')
    kits={k:paths(p.deref().get_raw_data()) for k,p in objects('MonoBehaviour').items()}
    # Extra layer art lives outside the Decal database. Keep it separate from
    # the 672 decal textures and avoid counting Sprite wrappers twice.
    extras={'brands':{k[6:]:p for k,p in entries if p.type.name=='Texture2D' and k.startswith('brand/') and k.endswith('_banner')},
            'charms':{k.split('/')[-1]:p for k,p in pictures.items() if k.startswith('_interior/omamori/')},
            'cars':{k:pictures[k] for k in kits if k in pictures}}
    for folder,images in extras.items():
        print('Additional vinyl:',folder,len(images))
        for name,ref in images.items():pictures['_decal/'+folder+'/'+name]=ref
    def db(k):return apk.resources['data/db/'+k].deref().get_raw_data()
    d=db('parts')
    groups={m[0][:-7].decode().lower():struct.unpack_from('<I',d,(m.end()+3)&~3)[0]
            for m in re.finditer(rb'[\w. -]+/[\w. -]+\.prefab',d)}
    assert len(groups)==1008 and not groups.keys()-pref.keys()
    groups={k:20 if v==27 else v for k,v in groups.items()}
    def body_slot(k):return 7 if k.startswith('_spoilers/') else groups.get(k)
    prices={}
    for folder in ('parts','spoilers','lugs','dampers','plugins','interiors','brakes','bumpers'):
        d=db(folder)
        for m in re.finditer(rb'[\w. -]+/(?:[\w. -]+/)*[\w. -]+\.prefab',d,re.I):
            prices[m[0][:-7].decode().lower()]=price(d,((m.end()+3)&~3)+4)
    assert not groups.keys()-prices.keys()
    d=db('rims');rims={}
    for m in re.finditer(rb'_Rims/[\w. -]+\.prefab',d):
        k=m[0][:-7].decode().lower()
        pos=(m.end()+3)&~3
        pos+=4+((struct.unpack_from('<I',d,pos)[0]+3)&~3)
        sizes=struct.unpack_from('<7i',d,pos)
        offsets=[i for i,n in enumerate(sizes[3:]) if n>=0]
        assert offsets==list(range(min(offsets),max(offsets)+1))
        rims[k]=(sum(i>=0 for i in sizes[:3]),len(offsets),min(offsets))
        prices[k]=price(d,pos+48)
    assert len(rims)==38
    engines=[k.split('/')[-1] for k in apk.resources if k.startswith('data/db/_engines/')]
    specs={k:engine_info(db('_engines/'+k)) for k in engines}
    intakes={k:v for info in specs.values() for k,v in info[3].items()}
    d=db('engines')
    stages=[(price(d,i),round(2*struct.unpack_from('<f',d,i+12)[0]))
            for start in (44,168,292,416) for i in range(start,start+120,20)]
    engmap=dict(zip(engines,'13b 13b_hert 13b_rew 1jz 2105_1jz miata_1jz 2105 3sge 4age miata_bp ca18 fa20 rb25 rb25-abomoon rb25-realize s14 s20 s50 sr20_b sr20_b sr20_r'.split()))
    items={o.peek_name():o for f in apk.files.values() for o in f.objects.values()
           if o.type.name in ('Mesh','Texture2D') and o.peek_name() in ('MAN','STIG-AO2','interior AO','ENGINE FA20')}
    obj=items['MAN'].read();h=MeshHandler(obj);h.process()
    v=pose(apk,h,obj);tri=np.array([f for g in h.get_triangles() for f in g])
    driver=batch(v,tri[v[tri,1].max(1)>.64],np.asarray(h.m_UV0)*[1,-1]+[0,1],7,0,600)
    suit=sheet(items['STIG-AO2'].read().image,small=True)
    cockpit=sheet(items['interior AO'].read().image,small=True)+sheet(items['ENGINE FA20'].read().image,small=True)
    cast,meshbytes=actors(apk)
    data=bytearray(b'FRL217V7'+bytes(24*SLOTS*8)+ui+cast)
    resolutions={}
    cache={};report=[];empty=set();covered=set();usedkits=set()
    def store(blob):
        if blob not in cache:
            cache[blob]=len(data)
            data.extend(blob)
        return cache[blob]
    def meshlist(nodes,slot,key,offset):
        parts=[];seen=set()
        for g,m,active,mesh,tex,col in nodes:
            if not mesh:continue
            name=mesh.deref().peek_name().upper()
            if not slot and (not active or not re.search('BODY|FRAME|GLASS|REARVIEW_MIRROR$|^S14_JAKE_',name)
                             or 'EXHAUST' in name or (key=='2105' and name.startswith('NA_'))):continue
            if name.startswith(('LIGHT_','LUGS_STOCK')) and slot!=24:continue
            if slot==21 and ('BOLT' in name or ('ET' in name and
                    ('ET2' if 'hayashi' in key else 'ET1' if 'longchamp' in key else 'ET0') not in name)):continue
            if slot==21 and not name.startswith('RIM'):continue
            if slot==25 and parts:break
            if slot==2 and re.search('NIGHT_ON|SIG_ON|SIGNAL_ON',name):continue
            if slot==1 and ('SIG_ON' in name or 'SIDE_ON' in name):continue
            if slot not in (1,2) and name.endswith('_ON'):continue
            if (name,tuple(m[:3,3].round(3))) in seen:continue
            seen.add((name,tuple(m[:3,3].round(3))))
            shape=unpack(mesh,m)
            if shape is None:continue
            v,t,uv=shape;v+=offset
            mat=0 if re.search('BODY|FENDER|SKIRT|HOOD|SPOILER|BUMPER|LIP',name) and 'FRAME' not in name else 1
            if 'GLASS' in name:mat=8 if slot in (1,2,4,5) else 9
            elif slot==2:
                mat=3 if 'BRAKE_ON' in name else 4 if 'BRAKE_OFF' in name else 5 if 'REVERSE_ON' in name else 12
            elif slot==1 and 'BODY' not in name:
                mat=10 if name.endswith('_ON') else 11 if name=='S13_LIGHT_HEAD_2_L' else 2
            elif slot==16:mat=14
            if key.startswith('_'):mat=15 if slot==21 else 14
            if tex and tex.deref().peek_name()=='ENGINE FA20':mat=13
            if tex and 25<=slot<=32:
                sheet=tex.deref().peek_name()
                if sheet=='interior AO':mat=6
                elif 'FRAME' in sheet.upper():mat=1
            if not slot and 'STEER_WHEEL' in name:continue
            if not slot and mat==1:t=t[v[t,1].max(1)>.55]
            if not len(t):continue
            color=[132,137,148]
            if mat==14:
                if tex:
                    im=tex.read().image.convert('RGB').resize((64,64))
                    a,b=(uv*64).astype(int).T%64
                    color=np.mean(np.asarray(im)[b,a],axis=0)
                if col is not None and np.ptp(col)>15:color=col
                if slot in (22,23,24,25,26,27,28,29,30,31,32,33,34) and key in pictures:
                    im=np.array(pictures[key].read().image.convert('RGBA').resize((24,24)))
                    pts=im[im[:,:,3]>120,:3].astype(float)
                    if len(pts):
                        sat=np.ptp(pts,axis=1)
                        color=pts[sat>=np.percentile(sat,80)].mean(0) if sat.max()>50 else pts.mean(0)
            parts.append((v,t,uv,mat,rgb565(color)))
        return parts
    @lru_cache(None)
    def encode(key,slot):
        if not key:return b''
        if slot in (36,37):
            if slot==37:return atlas(pictures[key].deref(),True)
            im=pictures[key].read().image.convert('RGBA')
            if key.split('/')[1] in extras:
                im=im.crop(im.getbbox())
                im.thumbnail((64,64),Image.Resampling.LANCZOS)
                tile=Image.new('RGBA',(64,64))
                tile.paste(im,((64-im.width)//2,(64-im.height)//2))
                im=tile
            resolutions[key],blob=decal(im)
            return blob
        nodes=list(walk(pref[key]))
        offset=-nodes[0][1][:3,3] if key.startswith('_') else np.zeros(3)
        parts=meshlist(nodes,slot,key,offset)
        if not parts:
            empty.add(key);return b''
        xyz=np.concatenate([p[0] for p in parts]);center=(xyz.max(0)+xyz.min(0))*.5
        total=sum(len(p[1]) for p in parts)
        cap={1:300,2:210,3:110,4:265,5:190,6:160,7:168,8:90,9:98,10:98,11:84,12:84,
             13:82,14:82,15:175,16:145,17:205,18:90,19:75,20:130,21:440,22:30,23:88,
             24:34,25:150,26:196,27:115,28:52,29:56,30:110,31:65,32:28,33:64,34:60,
             35:18,39:420,40:90,41:80,42:60,43:300}[slot]
        buf=b''
        for v,t,uv,mat,color in parts:
            if slot==21:
                v[:,:2]*=.224/max(.01,np.linalg.norm(xyz[:,:2],axis=1).max())
                v[:,2]+=.144-xyz[:,2].max()
            if slot==23:v=v[:,[0,2,1]]+[0,.29,-.13]
            if slot==25:v[:,0]-=center[0]
            if slot==26:
                # Preserve the hub pivot. Some prefabs lie face up in the asset.
                if np.ptp(xyz[:,1])<np.ptp(xyz[:,2]):
                    v=v[:,[0,2,1]]*[1,1,-1]
                else:
                    angle=np.arctan2(nodes[0][1][2,1],nodes[0][1][1,1])%np.pi
                    co,si=np.cos(angle),np.sin(angle)
                    v=v@np.array([[1,0,0],[0,co,-si],[0,si,co]])
                assert np.abs(v[:,2]).max()<.13
            if slot in (27,28,29,31,32,35):
                v-=center
                v+= {27:(0,0,0),28:(0,.59,.13),29:(.09,.53,-.01),
                     31:(0,.89,.45),32:(0,1.095,.12),35:(0,.54,-2.02)}[slot]
            if slot in (39,43):
                v=v[:,[0,2,1]]*[1,1,-1]+[0,.24,.89]
            elif slot>=40:
                v-=center
                if slot==41:v=v[:,[0,2,1]]
                v+={40:(-.37,.63,1.22),41:(0,.49,1.78),42:(.4,.64,1.4)}[slot]
            buf+=batch(v,t,uv,mat,color,max(5,round(cap*(1.36 if slot<=21 else 1)*len(t)/total)))
        return buf
    def choices(prefix):return [k for k in pref if k.startswith(prefix)]
    common={21:choices('_rims/'),22:choices('_brakes/'),23:choices('_dampers/'),24:choices('_lugs/'),
            33:['']+choices('_plugins/front'),34:['']+choices('_plugins/tsur'),35:['']+choices('_interior/license'),
            36:['']+[k for k in pictures if k.startswith('_decal/')]}
    # Keep the original grouping and start with geometric shapes.
    buckets=['basic','basic2','char','slapstickers','logo','cartoon','banner','logo2','anime','color',*extras]
    assert len(common[36])==673+sum(map(len,extras.values()))
    common[36][1:]=sorted(common[36][1:],key=lambda k:buckets.index(k.split('/')[1]))
    starts=[next(i for i,k in enumerate(common[36]) if k.startswith('_decal/'+b+'/')) for b in buckets]
    for i,name in enumerate('seat steeringwheel speedometer shifter handbrake harness gauge omamori'.split(),25):
        common[i]=([''] if i>=30 else [])+choices('_interior/'+name+'/')
    for i,kind in enumerate(('t','ic','af'),40):
        common[i]=['']+choices('_engines/_upgrades/'+kind)
    cars=db('cars');metadata=[];defaults=[];colors=[];columns=[]
    for idx,(title,key,kit,engine) in enumerate(models):
        nodes=list(walk(apk.resources['car/'+key]))
        anchors={g:m[:3,3] for g,m,*_ in nodes}
        fl=anchors['wheel_tire_L'];rl=anchors['wheel_tire_RL']
        offset=np.array([0,.32-fl[1],0])
        wing=next(p for g,p in anchors.items() if g.startswith('SpoilerLocator'))+offset
        seat=next((p+offset for g,p in anchors.items() if g.startswith('SEAT_')),np.zeros(3))
        hub=next(p+offset for g,p in anchors.items() if g=='STEERING_WHEEL' or g.endswith('_STEER_WHEEL'))
        dash=anchors.get('INTERIOR_SPEEDOMETER',np.zeros(3))+offset
        if abs(dash[0])<.2:dash=hub+[0,.072,.225]
        # Allow clearance for deep aftermarket bosses and the simplified dashboard.
        hub=hub+[0,.009,-.038]
        dash[2]=max(dash[2],hub[2]+.245)
        columns.append(np.rint(np.r_[hub,dash]*1000).astype(int))
        header=struct.pack('<8h',*np.rint(np.array([-fl[0],fl[2],-rl[0],rl[2],wing[1],wing[2],seat[1],seat[2]])*1000).astype(int))
        sheets={}
        for g,m,active,mesh,tex,col in nodes:
            if not mesh or not tex or not active:continue
            name=mesh.deref().peek_name().upper()
            for part in ('BODY','FRAME','GLASS'):
                if part in name and part not in sheets and (part!='BODY' or 'FRAME' not in name):
                    sheets[part]=tex.deref()
        body=atlas(sheets['BODY'])
        trim=atlas(sheets['FRAME'])
        mask=sheets['GLASS'].read().image.convert('RGBA').getchannel('A').resize((64,64),Image.Resampling.LANCZOS)
        p=((np.asarray(mask,dtype='u2')+42)//85).astype('u1')
        base=header+body+trim+suit+cockpit+(p[:,::4]|(p[:,1::4]<<2)|(p[:,2::4]<<4)|(p[:,3::4]<<6)).tobytes()
        assert len(base)==19632
        base+=driver
        shapes=meshlist(nodes,0,key,offset)
        total=sum(len(t) for v,t,*_ in shapes)
        for v,t,uv,mat,c in shapes:base+=batch(v,t,uv,mat,c,max(8,round(2050*len(t)/total)))
        start=cars.lower().index((key+'.prefab').encode())
        if idx==12:start=cars.lower().index((key+'.prefab').encode(),start+1)
        end=(start+len(key)+7+3)&~3
        end+=4+((struct.unpack_from('<I',cars,end)[0]+3)&~3)
        mass=struct.unpack_from('<I',cars,end)[0]
        assert 750<=mass<=1600
        basecolor=cars[end+12:end+15]
        colors.append(rgb565(basecolor))
        stockskin=cars[end+20:end+20+struct.unpack_from('<I',cars,end+16)[0]].decode().lower()
        if idx==10:stockskin='_applique/fc3s-hert-spec'
        rim=cars.index(b'_Rims/',end)
        lowering,_,front,rear,_,_=struct.unpack_from('<6f',cars,rim-28)
        size,et,rimcolor,_=struct.unpack_from('<4I',cars,(cars.index(b'.prefab',rim)+10)&~3)
        stock=paths(cars[end:cars.index(b'.prefab',cars.index(b'_Brakes/',rim))+7])
        metadata.append((title,mass))
        family=kits[kit][0].split('/')[0]
        options={k:v.copy() for k,v in common.items()}
        options[0]=[title]
        for j in range(1,21):
            pool=[k for k,s in groups.items() if s==j and k.startswith(family+'/')]
            if family=='s13':pool=[k for k in pool if ('/180sx' in k)==(idx==13) or j in (16,17)]
            if family=='r32':pool=[k for k in pool if ('4d' if idx==14 else '2d') not in k]
            if j==7:pool+=choices('_spoilers/')
            if j in (4,5):pool+=choices('_bumpers/bash_bar_'+('front' if j==4 else 'rear'))
            default=next((k for k in kits[kit] if body_slot(k)==j),'')
            options[j]=list(dict.fromkeys([default]+pool+([''] if j in (4,5,7,11,12,13,14,17,18) else [])))
            covered.update(pool)
        for j in range(21,30):
            default=next((k for k in stock if k in options[j]),None)
            assert default,(title,j,stock)
            options[j].insert(0,options[j].pop(options[j].index(default)))
        assert set(kits[kit])=={options[j][0] for j in range(1,21)}-{''}
        for j in (40,41,42):
            options[j][1:]=sorted(options[j][1:],key=lambda s:(re.sub(r'\d','',s),s))
        prefix={'na':'miata','fd3':'fd3s','jzx100chaser':'jzx100','jzx100mkii':'jzx100','fc3s-hert':'fc3s'}.get(family,family)
        options[37]=['']+[k for k in pictures if k.startswith('_applique/') and not k.endswith('_icon')
                          and (k.split('/')[1].startswith(prefix) or re.match(r'd\d$',k.split('/')[1]))]
        options[38]=[kit]+[k for k,v in kits.items() if k!=kit and v and v[0].split('/')[0]==family
                          and (family!='s13' or k.startswith('180sx')==(idx==13))
                           and (family!='r32' or ('2d' in k)==(idx==14))]
        sizes,offsets,first=rims[options[21][0]]
        preset=[options[37].index(stockskin),min(size,sizes-1),max(0,min(et-first,offsets-1)),rimcolor,
                round(max(0,-lowering)*5),round(front),round(rear)]
        defaults.append(preset)
        usedkits.update(options[38])
        options[39]=[engine]+[k for k in engines if k!=engine and 'jake' not in k and car_ids[idx] in specs[k][0]]
        options[43]=[k for e in options[39] for k in specs[e][3]]
        limits=[];listing={}
        for j in range(SLOTS):
            records=b'';size=0;listing[j]=[]
            for name in options[j]:
                flags=aux=bonus=0
                cost=prices.get(name,0)
                if j==0:blob=base
                elif j==38:
                    indexes=[0]*20
                    for part in kits[name]:
                        s=body_slot(part)
                        if s and part in options[s]:indexes[s-1]=options[s].index(part)
                    blob=bytes(indexes)
                elif j==39:
                    flags=engines.index(name)
                    _,cost,levels,kitmap=specs[name]
                    aux=options[43].index(next(iter(kitmap)))*8+len(kitmap)
                    blob=levels+encode('_engines/'+engmap[name],j)
                elif j==43:
                    cost,flags,bonus,aux=intakes[name]
                    blob=encode(name,j)
                else:
                    blob=encode(name,j)
                    if j==36 and name:flags=resolutions[name]
                    if j==21:flags,aux,bonus=rims[name]
                    if name.startswith('_spoilers/'):flags=1
                    if name.startswith('_bumpers/'):flags=2
                if name and not blob and j!=43:continue
                label=re.sub(r'^.*?/([^/]+)$',r'\1',name).upper().replace('_',' ')
                label=re.sub(r'^(?:S13|NA|S14|S15|R32|JZX100|E36|GT86|180SX|AE86|E30|ALTEZZA|2105|FD|FC|KPGC10) (?:BODY |FRAME )?','',label) if j not in (0,38) else label
                label=label.replace('STEERING WHEEL ','').replace('FRONT TOW ','').replace('LICENSE PLATE ','')
                if j==36 and name:label=name.split('/')[-2].upper()[:8]+' '+label
                if j==43:
                    label=('TURBO KIT ' if flags else 'ITB KIT ' if bonus else 'STOCK ')+name[-1]
                if len(label)>18:label=label[:8]+' '+label[-9:]
                records+=struct.pack('<IIHBB20sHH',store(blob),zlib.crc32(blob),len(blob),flags,aux,(label or 'OFF').encode('ascii','replace'),cost,bonus)
                size=max(size,len(blob));listing[j].append(name)
            struct.pack_into('<IHH',data,8+(idx*SLOTS+j)*8,store(records),len(records)//36,size)
            limits.append(size)
        report.append(dict(name=title,mass=mass,slots=listing,maximum=sum(limits),limits=limits,
                           stock=dict(paint=basecolor.hex(),skin=stockskin,settings=preset)))
        print(title,len(base),sum(limits),flush=True)
    print('Empty:',sorted(empty),'missing',groups.keys()-covered,'kits',kits.keys()-usedkits)
    # The HERT stock kit is a locator only; all its geometry is on the motor.
    assert empty=={'_engines/13b_hert_kit0'} and not groups.keys()-covered and not kits.keys()-usedkits
    assert {e for r in report for e in r['slots'][39]}==set(engines)
    for m in range(24):
        offset,count,_=struct.unpack_from('<IHH',data,8+(m*SLOTS+36)*8)
        assert count==len(resolutions)+1
        assert all(data[offset+36*i+10] in (32,48,60,64) for i in range(1,count))
    (work/'FRL217.PAK').write_bytes(data)
    (root/'catalog.json').write_text(json.dumps(report,indent=1),'utf8')
    with (work/'fleet.h').open('w') as f:
        print('static const char *const cars[]={'+','.join('"'+s+'"' for s,m in metadata)+'};',file=f)
        print('static const uint16_t mass[]={'+','.join(str(m) for s,m in metadata)+'};',file=f)
        print('static const uint16_t originalPaint[]={'+','.join(map(str,colors))+'};',file=f)
        print('static const int16_t columns[][6]={'+','.join('{'+','.join(map(str,a))+'}' for a in columns)+'};',file=f)
        print('static const uint8_t defaults[][7]={'+','.join('{'+','.join(map(str,a))+'}' for a in defaults)+'};',file=f)
        print('static const uint16_t categories[]={'+','.join(map(str,starts))+'};',file=f)
        print('#define DECAL_COUNT',len(common[36])-1,file=f)
        print('static const char *const categoryNames[]={'+','.join('"'+b.upper()+'"' for b in buckets)+'};',file=f)
        print('#define PACK_SIZE',len(data),file=f)
        assert max(sum(r['limits'][39:]) for r in report)<=11000
        print('#define CAST_MESH',meshbytes,file=f)
        print('#define GARAGE_BYTES',max(sum(r['limits'][:39]) for r in report),file=f)
        print('#define CAST_BYTES',len(cast),file=f)
        print('#define CAST_CRC '+str(zlib.crc32(cast))+'u',file=f)
        print('#define CAST_OFFSET',8+24*SLOTS*8+len(ui),file=f)
        print('static const uint16_t intakePrices[]={'+','.join(str(v) for v,_ in stages)+'};',file=f)
        print('static const uint8_t intakeGain[]={'+','.join(str(v) for _,v in stages)+'};',file=f)
    print('Decal resolution',Counter(resolutions.values()))
    print('Pack',len(data),'bytes')

if __name__=='__main__':main(Package(),(work/'ui.dat').read_bytes() if (work/'ui.dat').exists() else b'')
