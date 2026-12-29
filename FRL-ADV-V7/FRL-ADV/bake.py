"""Pack indexed 3D geometry, ground material, markers and route. No sprite frames."""
from assets import Package,MeshHandler,mesh_data,np,root,os,struct
from PIL import Image,ImageDraw,ImageFilter
import math
import silvia
import parts
import catalog
from instruments import instruments
from pathlib import Path
work=Path(os.environ['TEMP'])/'opencode/frl-build'
work.mkdir(exist_ok=True)

def samples(p,w,h):
    a,b,c=p
    x0,y0=np.maximum(0,np.floor(p.min(0)).astype(int))
    x1,y1=np.minimum([w,h],np.ceil(p.max(0)).astype(int)+1)
    if x0>=x1 or y0>=y1:return None
    u,v=b-a,c-a
    det=u[0]*v[1]-v[0]*u[1]
    if abs(det)<.00001:return None
    y,x=np.mgrid[y0:y1,x0:x1]
    dx=x+.5-a[0];dy=y+.5-a[1]
    s=(dx*v[1]-dy*v[0])/det;t=(dy*u[0]-dx*u[1])/det
    mask=(s>=-1e-6)&(t>=-1e-6)&(s+t<=1.000001)
    return y[mask],x[mask],np.stack([(1-s-t)[mask],s[mask],t[mask]],axis=1)

routes=('practice routea','practice solo','practice2 solo','practice 3 solo')
def route(apk,index=1):
    raw=apk.resources['pathtrainning/'+routes[index]].deref().get_raw_data()
    length,n=struct.unpack_from('<fI',raw,68)
    pts=np.frombuffer(raw,'<f4',offset=76).reshape(n,17)[:,[0,2]]
    dist=np.linalg.norm(np.diff(pts,axis=0),axis=1)
    assert n==201 and abs(dist.sum()-length)<1 and dist.max()<10
    return pts

def layouts(apk,table):
    paths=[];markers=[];blocks=[];offsets=[0];ends=[0]
    for index,level in enumerate(('level20','level19','level21','level23')):
        paths.append(route(apk,index))
        for o in apk.objects(level,'MeshCollider'):
            g=o.read().m_GameObject.read()
            if 'CONE' in g.m_Name:
                tr=g.m_Component[0].component
                markers.append(silvia.matrix(tr)[[0,2],3])
        offsets.append(len(markers))
        cache={}
        for o in apk.objects(level,'MeshRenderer'):
            r=o.read();g=r.m_GameObject.read()
            if not g.m_Name.startswith('FD_STUFF_BLOCK') or g.m_Name=='FD_STUFF_BLOCK_2_001':continue
            p=next(c.component for c in g.m_Component if c.component.type.name=='MeshFilter').read().m_Mesh
            if p.m_PathID not in cache:
                h=MeshHandler(p.read());h.process()
                cache[p.m_PathID]=(np.array(h.m_Vertices),h.get_triangles())
            v,faces=cache[p.m_PathID]
            if not r.m_StaticBatchInfo.subMeshCount:
                m=silvia.matrix(g.m_Component[0].component)
                v=v@m[:3,:3].T+m[:3,3]
            tris=v[np.array(faces[r.m_StaticBatchInfo.firstSubMesh])]
            assert len(tris)%18==0
            for block in tris.reshape(-1,54,3):
                p=block[:,[0,2]]
                center=p.mean(0)
                axis=np.linalg.svd(p-center,full_matrices=False)[2][0]
                d=(p-center)@axis
                a=center+axis*d.min();b=center+axis*d.max()
                blocks.append([*a,*(b-a)])
        ends.append(len(blocks))
    print('Route offsets',offsets,ends)
    table('int16_t','courses',np.rint(np.array(paths)*32))
    table('int16_t','cones',np.rint(np.array(markers)*32))
    table('uint16_t','markerStart',offsets)
    table('int16_t','dividers',np.rint(np.array(blocks)*64))
    table('uint16_t','dividerStart',ends)

def surface_colors(rgb,road):
    idx=np.zeros(road.shape,'u1');palette=[]
    for j,mask in enumerate((road,~road)):
        im=Image.fromarray(rgb[mask][None])
        q=im.quantize(8,method=Image.Quantize.MAXCOVERAGE,kmeans=5)
        idx[mask]=np.asarray(q)[0]+j*8
        colors=q.getpalette()[:24]
        palette.extend(colors+colors[:3]*((24-len(colors))//3))
    return idx,palette

def track(apk):
    # Unity static batches already contain world-space vertex positions.
    rgb=np.zeros((768,1536,3),float)+[138,165,83]
    asphalt=np.zeros((768,1536),bool)
    cache={}
    items={}
    mesh={}
    for r in apk.objects('level19','MeshRenderer'):
        renderer=r.read()
        obj=renderer.m_GameObject.read()
        items[obj.m_Name]=(renderer,obj)
    for name in ['GROUND_G2','GROUND_T2','GROUND_T1','skid1','skid2','skid3','skid4',
                 'GROUND_G1','GROUND_G3','GROUND_G4','GROUND_T3','FD_STUFF_LIGHTS2','FD_STUFF_TIRE',
                 'FD_STUFF_BLOCK_2_001']:
        r,g=items[name]
        mp=next(c.component for c in g.m_Component if c.component.type.name=='MeshFilter').read().m_Mesh
        if mp.m_PathID not in cache:
            m=MeshHandler(mp.read());m.process()
            cache[mp.m_PathID]=(np.array(m.m_Vertices),np.array(m.m_UV0),m.get_triangles())
        v,uv,tris=cache[mp.m_PathID]
        if not name.startswith('skid'):
            mesh[name]=v[np.array(tris[r.m_StaticBatchInfo.firstSubMesh])]
        if not name.startswith('skid') and name not in ('GROUND_G2','GROUND_T2','GROUND_T1'):continue
        mat=r.m_Materials[0].read()
        tex=dict(mat.m_SavedProperties.m_TexEnvs)['_MainTex'].m_Texture.read()
        data=np.asarray(tex.image.convert('RGBA'))
        for tri in tris[r.m_StaticBatchInfo.firstSubMesh]:
            ids=list(tri)
            hit=samples(v[ids][:,[0,2]]*6+[768,384],1536,768)
            if hit is None:continue
            y,x,b=hit
            t=b@uv[ids]
            q=data[((1-t[:,1])*len(data)).astype(int)%len(data),(t[:,0]*data.shape[1]).astype(int)%data.shape[1]]
            if name.startswith('skid'):
                rgb[y,x]*=(1-q[:,3:4]/117)
            elif name.startswith('GROUND_T'):
                rgb[y,x]=q[:,:3]*[.84,.85,.86]+[43,44,47]
                asphalt[y,x]=True
            else:rgb[y,x]=q[:,:3]
    # Keep road/non-road in separate index ranges for wheel contact tests.
    edge=np.asarray(Image.fromarray(asphalt.astype('uint8')).filter(ImageFilter.MinFilter(3)))==0
    rgb[edge&asphalt]=[235,231,201]
    rgb=np.clip(rgb,0,255).astype('uint8')
    idx,palettes=surface_colors(rgb,asphalt)
    cones=[]
    for o in apk.objects('level19','MeshCollider'):
        g=o.read().m_GameObject.read()
        if 'CONE' in g.m_Name:
            tr=g.m_Component[0].component.read()
            assert tr.m_Father.m_PathID==829
            cones.append([tr.m_LocalPosition.x,tr.m_LocalPosition.z])
    assert len(cones)==49
    preview=Image.fromarray(rgb)
    draw=ImageDraw.Draw(preview)
    draw.line([tuple(x) for x in route(apk)*6+[768,384]],fill='#ffbb26',width=2)
    for x,z in cones:draw.ellipse((764+6*x,380+6*z,772+6*x,388+6*z),fill='#f24f25')
    preview.save(work/'track.png')
    return compress(idx,palettes,rgb,asphalt,'asphalt'),np.array(palettes).reshape(-1,3),mesh

def compress(idx,palettes,rgb,asphalt,name):
    # 1536x768. Each 32x24 region either repeats one tile or references
    # a bank of sixteen different tiles. Prioritize areas with painted detail.
    blocks=idx.reshape(128,6,192,8).transpose(0,2,1,3).reshape(-1,48)
    unique,ids,freq=np.unique(blocks,axis=0,return_inverse=True,return_counts=True)
    palette=np.array(palettes).reshape(-1,3)
    # Keep road class independent of luminance (light paint must never
    # become grass). Match chroma as well as brightness inside each class.
    levels=np.column_stack((palette*.58,(np.arange(16)>=8)*174)).astype('f')
    vectors=levels[unique]
    code,best=catalog.codebook(unique,freq,levels,256,7)
    tiles=best[ids.ravel()].reshape(32,4,48,4).transpose(0,2,1,3).reshape(-1,16)
    v=levels[code].reshape(256,-1)
    # Minimize reconstruction error when replacing all 16 tiles by one.
    cells=vectors[ids.ravel()].reshape(32,4,48,4,-1).transpose(0,2,1,3,4).reshape(1536,16,-1)
    means=cells.mean(1)
    coarse=(np.square(v).sum(1)[None]-2*np.einsum('ij,kj->ik',means,v)).argmin(1)
    benefit=(np.square(cells-v[coarse,None])-np.square(cells-v[tiles])).sum((1,2))
    detailed=benefit.argsort()[-704:]
    directory=coarse.astype('<u2');directory[detailed]=256+np.arange(704)
    out=np.tile(coarse[:,None],(1,16));out[detailed]=tiles[detailed]
    restored=code[out.reshape(32,48,4,4).transpose(0,2,1,3)].reshape(128,192,6,8).transpose(0,2,1,3).reshape(idx.shape)
    print('Track grip mismatch pixels',np.count_nonzero((restored<8)!=asphalt),'of',asphalt.size)
    print('Track RGB mean absolute error',np.abs(rgb.astype(float)-palette[restored]).mean())
    Image.fromarray(palette[restored].astype('u1')).resize((768,384)).save(work/(name+'.png'))
    packed=np.r_[directory.view('u1'),tiles[detailed].ravel(),(code[:,::2]|(code[:,1::2]<<4)).ravel()]
    assert len(packed)==20480
    return packed

def skyline(apk,table,model):
    shapes=[];colors=[]
    for o in apk.objects('level19','MeshRenderer'):
        r=o.read();g=r.m_GameObject.read()
        if not g.m_Name.startswith('MOUNTAINS_001'):continue
        h=MeshHandler(next(x.component.read().m_Mesh.read() for x in g.m_Component if x.component.type.name=='MeshFilter'))
        h.process()
        m=silvia.matrix(g.m_Component[0].component)
        v=np.asarray(h.m_Vertices)@m[:3,:3].T+m[:3,3]
        tri=np.array(h.get_triangles()[0]);shapes.append(v[tri])
        im=dict(r.m_Materials[0].read().m_SavedProperties.m_TexEnvs)['_MainTex'].m_Texture.read().image.convert('RGB')
        u,w=(np.asarray(h.m_UV0)[tri].mean(1)*im.width).astype(int).T
        colors.extend(pack(np.array(im)[-1-w,u]*.85+[10,20,28]))
    model('mountains',np.concatenate(shapes),colors,32)
    import trees
    trees.write(apk)

def wheels():
    parts=[]
    def quad(a,b,c,d,col):
        parts.append((np.array([[a,b,c],[a,c,d]],float),col))
    # Plate and floor. Wheels now use the APK meshes in parts.py.
    quad((-.71,-1.7,.22),(.71,-1.7,.22),(.71,1.85,.22),(-.71,1.85,.22),'13192b')
    quad((-.24,2.07,.42),(.24,2.07,.42),(.24,2.07,.63),(-.24,2.07,.63),'ffd145')
    quad((-.17,2.08,.46),(.17,2.08,.46),(.17,2.08,.56),(-.17,2.08,.56),'363544')
    quad((-.79,1.98,.16),(.79,1.98,.16),(.79,1.98,.24),(-.79,1.98,.24),'1a2636')
    # Convert the part coordinates to right, up, forward.
    faces=np.concatenate([p for p,c in parts])
    palette=np.array([list(bytes.fromhex(c)) for p,c in parts for _ in p])
    normal=np.cross(faces[:,1]-faces[:,0],faces[:,2]-faces[:,0])
    normal/=np.maximum(.00001,np.linalg.norm(normal,axis=1,keepdims=True))
    light=.72+.27*abs(normal[:,2])+.055*normal[:,1]+.06*normal[:,0]
    colors=np.clip(palette*light[:,None],1,255).astype('uint8')
    return faces[:,:,[0,2,1]]*[1,1,-1],pack(colors)

def pack(palette):
    return [((int(r)>>3)<<11)|((int(g)>>2)<<5)|(int(b)>>3) for r,g,b in palette]

def compact(faces):
    # Three nine-bit indices and a five-bit local colour index.
    palette,ids=np.unique(faces[:,3],return_inverse=True)
    if len(palette)>32:
        rgb=np.stack([palette>>11,(palette>>6)&31,palette&31],1)*8
        image=Image.fromarray(rgb[ids].astype('uint8')[None]).quantize(32,kmeans=2)
        ids=np.asarray(image).ravel().astype(int)
        palette=pack(np.array(image.getpalette()[:96]).reshape(-1,3))
    return palette,faces[:,:3].astype('int64')@[1,512,262144]+(ids.astype('int64')<<27)

def workshop(apk,ui,out):
    cache={};textures={};pieces=[[],[]]
    for o in apk.objects('level2','MeshRenderer'):
        r=o.read();g=r.m_GameObject.read()
        mp=next((x.component.read().m_Mesh for x in g.m_Component if x.component.type.name=='MeshFilter'),None)
        if not mp or mp.read().m_VertexData.m_VertexCount!=11472:continue
        name=g.m_Name
        if name=='GARAGE':
            tex=dict(r.m_Materials[0].read().m_SavedProperties.m_TexEnvs)['_MainTex'].m_Texture.read().image
            # Preserve low-contrast seams in the concrete. Bake falloff at
            # the walls and the soft shadow under the parked car.
            tex=tex.convert('RGB')
            w,h=tex.size
            floor=np.array(tex).astype(float)
            y,x=np.mgrid[:h,:w]
            u=(x*256/w-96)/92;v=(y*256/h-181)/68
            shade=1-.18*np.maximum(abs(u),abs(v))**4-.28*np.exp(-10*u*u-5*v*v)
            region=(y>=h*.425)&(x<w*.75)
            floor[region]=((floor[region]-140)*2.5+[147,149,152])*shade[region,None]
            wall=catalog.sheet(Image.fromarray(floor.clip(0,255).astype('u1')))
        if name in ('GARAGE','GARAGE_Ground (1)','Reflective Floor'):continue
        if mp.m_PathID not in cache:
            m=MeshHandler(mp.read());m.process()
            cache[mp.m_PathID]=(np.array(m.m_Vertices),np.array(m.m_UV0),m.get_triangles())
        v,uv,t=cache[mp.m_PathID];faces=np.array(t[r.m_StaticBatchInfo.firstSubMesh])
        tex=dict(r.m_Materials[0].read().m_SavedProperties.m_TexEnvs).get('_MainTex')
        if not tex or not tex.m_Texture:continue
        key=tex.m_Texture.deref().peek_name()
        if key not in textures:textures[key]=np.asarray(tex.m_Texture.read().image.convert('RGB'))
        pixels=textures[key];h,w=pixels.shape[:2]
        xyz=v[faces];mids=xyz.mean(1)
        u,b=(uv[faces].mean(1)*[w,h]).astype(int).T
        colors=pixels[(-1-b)%h,u%w]
        pts,ids=np.unique(xyz.round(4).reshape(-1,3),axis=0,return_inverse=True)
        cap=100 if name in ('ENGINE_HOIST','DESK','WHEEL_TIRE_S_004') else 44 if name.startswith(('chest','wood_chest','tyre_RACK','floor_jack')) else 8
        f=ids.reshape(-1,3).astype('int32')
        if len(f)>cap:pts,f=catalog.fs.simplify(pts,f,target_count=cap)
        if not len(f):continue
        tri=pts[f];nearest=np.argmin(((tri.mean(1)[:,None]-mids)**2).sum(2),axis=1)
        pieces[int(len(pieces[0])>0 and sum(len(q[0]) for q in pieces[0])>360)].append((tri,colors[nearest]))
    print('#define ROOM_OFFSET',8+24*catalog.SLOTS*8+len(ui),file=out)
    ui.extend(wall)
    room=bytearray()
    def add(tri,colors):
        pts,ids=np.unique(np.rint(tri.reshape(-1,3)*128).astype('<i2'),axis=0,return_inverse=True)
        if len(pts)>420:
            n=len(tri)//2;add(tri[:n],colors[:n]);add(tri[n:],colors[n:]);return
        pal,packed=compact(np.column_stack([ids.reshape(-1,3),pack(colors)]))
        room.extend(struct.pack('<HH',len(pts),len(tri)))
        room.extend(np.pad(np.array(pal), (0,32-len(pal))).astype('<u2').tobytes())
        room.extend(pts.tobytes())
        if len(room)%4:room.extend(b'\0\0')
        room.extend(packed.astype('<u4').tobytes())
        print('Garage',len(pts),len(tri),len(room))
    for group in pieces:add(*(np.concatenate(a) for a in zip(*group)))
    assert len(room)<=11000
    print('#define ROOM_BYTES',len(room),file=out)
    print('#define ROOM_CRC',str(catalog.zlib.crc32(room))+'u',file=out)
    ui.extend(room)
if __name__=='__main__':
    apk=Package()
    tex,pal,scene=track(apk)
    car,paint=wheels()
    with (work/'course.h').open('w') as f:
        ui=bytearray()
        def table(kind,name,x):
            vals=np.array(x).flatten()
            if name in ('cards','guidePixels','ground'):
                print('#define',name+'Offset',len(ui),file=f)
                ui.extend(vals.astype('u1').tobytes())
                return
            print('static const',kind,name+'[]={',file=f)
            for i in range(0,len(vals),32):
                print(','.join(str(int(v)) for v in vals[i:i+32])+',',file=f)
            print('};',file=f)
        parts.export(apk,table,f)
        instruments(apk,table,f)
        table('uint8_t','ground',tex)
        print('#define GROUND_CRC',str(catalog.zlib.crc32(tex.astype('u1').tobytes()))+'u',file=f)
        workshop(apk,ui,f)
        (work/'ui.dat').write_bytes(ui)
        table('uint16_t','surface',pack(pal))
        layouts(apk,table)
        walls=set()
        for n,tris in scene.items():
            if not n.startswith('FD_STUFF_BLOCK'):continue
            for tri in tris:
                if tri[:,1].max()<.45:continue
                p=tri[:,[0,2]]
                pair=max(((0,1),(1,2),(2,0)),key=lambda ij:np.linalg.norm(p[ij[0]]-p[ij[1]]))
                a,b=sorted(tuple(np.rint(q*64).astype(int)) for q in p[list(pair)])
                if np.linalg.norm(np.subtract(a,b))<64:continue
                count=math.ceil(np.linalg.norm(np.subtract(a,b))/320)
                pts=np.rint(np.linspace(a,b,count+1)).astype(int)
                for start,end in zip(pts,pts[1:]):walls.add((*start,*(end-start)))
        table('int16_t','walls',sorted(walls))
        print('Collision edges',len(walls))
        def model(name,tri,colors,scale):
            quant=np.rint(tri*scale).astype(int).reshape(-1,3)
            assert abs(quant).max()<32768
            v,t=np.unique(quant,axis=0,return_inverse=True)
            assert len(v)<=420
            ids=t.reshape(-1,3)
            valid=np.all(np.diff(np.sort(ids,axis=1),axis=1)>0,axis=1)
            faces=np.column_stack([ids,colors])[valid]
            table('int16_t',name+'V',v)
            palette,packed=compact(faces)
            table('uint16_t',name+'P',palette)
            table('uint32_t',name+'T',packed)
            print('static const Mesh',name,'={',name+'V,',name+'T,',name+'P,',len(v),',',len(faces),',1.f/',scale,'};',file=f)
            print(name,len(v),len(faces))
        model('s13',car,paint,4096)
        skyline(apk,table,model)
        model('road',np.concatenate([scene[n] for n in ('GROUND_T1','GROUND_T2','GROUND_G2')]),[0]*420,128)
        for key,prefix,base in [('fields','GROUND_',[136,165,83]),('barrier','FD_STUFF_BLOCK',[250,247,226]),
                                ('lights','FD_STUFF_LIGHTS',[133,151,158]),('tires','FD_STUFF_TIRE',[55,57,65])]:
            tris=np.concatenate([v for n,v in scene.items() if n.startswith(prefix) and n not in ('GROUND_T1','GROUND_T2','GROUND_G2')])
            norm=np.cross(tris[:,1]-tris[:,0],tris[:,2]-tris[:,0])
            norm/=np.maximum(.00001,np.linalg.norm(norm,axis=1,keepdims=True))
            color=np.tile(base,(len(tris),1))
            if key=='barrier':
                color[(np.floor(tris.mean(1)[:,[0,2]].sum(axis=1)/3)%2)==0]=[236,73,43]
            factor=.7+.29*abs(norm[:,1])+.09*norm[:,0]
            model(key,tris,pack(np.clip(color*factor[:,None],0,255)),64 if key=='fields' else 128)
    if '--scene' not in __import__('sys').argv:catalog.main(apk,ui)
