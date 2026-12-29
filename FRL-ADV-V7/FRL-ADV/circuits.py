"""Export road UVs, racing lines and one bounded SD record per race."""
from bake import Package,MeshHandler,np,silvia,Image,ImageDraw,ImageFilter,work,layouts,pack,compress,samples,surface_colors
import re,struct,zlib,math

extra=[
 ('EBISU SCHOOL','EBS',11,'school solo','GROUND_GROUND'),
 ('EBISU MINAMI','EBM',10,'minami score','GROUND'),
 ('GRANGE','GRANGE',12,'grangesolo','ground_road ground_road1 ground_road2'),
 ('MEIHAN C','MHC',18,'meihan solo','MEIHAN_GROUND MEIHAN_GROUND_001'),
 ('IRWINDALE','IR',17,'irwindale300h','GROUND_BASIC'),
 ('HIROSHIMA','SHC',24,'hiroshima1 solo','GROUND_MAIN'),
 ('USAIR A','USAIR',25,'usair solo','GROUND_ROAD GROUND_ROAD1 GROUND_ROAD2'),
 ('USAIR B','USAIR-2',26,'usair-2 solo','GROUND_ROAD GROUND_ROAD1 GROUND_ROAD2'),
 ('NIKKO','NIKKO',29,'nikko solo','GROUND_TRACK_MAIN GROUND_TRACK_MAIN2'),
 ('NIKKO 3PATSU','NIKKO',30,'nikko3 solo','GROUND_TRACK_MAIN GROUND_TRACK_MAIN2'),
 ('NIKKO TA','NIKKO',31,'nikko ta','GROUND_TRACK_MAIN GROUND_TRACK_MAIN2'),
 ('GUNSAI FULL','GUNSAIF',14,'gunsai_leader','GROUND_ROAD')]

def line(apk,key):
    b=apk.resources['pathtrainning/'+key].deref().get_raw_data()
    off=next(i for i in range(52,104,4) if struct.unpack_from('<I',b,i-4)[0]*68==len(b)-i)
    xyz=np.frombuffer(b,'<f4',offset=off).reshape(-1,17)[:,:3].astype(float)
    xy=xyz[:,[0,2]]
    arc=np.r_[0,np.cumsum(np.linalg.norm(np.diff(xy,axis=0),axis=1))]
    assert 300<arc[-1]<4000 and np.linalg.norm(xy[-1]-xy[0])<15
    return np.stack([np.interp(np.linspace(0,arc[-1],201),arc,v) for v in xyz.T],1)

def terrain(elev,scale,bounds,path,ref,level):
    from scipy.spatial import Delaunay,cKDTree
    from scipy.interpolate import LinearNDInterpolator
    from scipy.ndimage import distance_transform_edt,gaussian_filter
    # Fill off-road gaps from the nearest road. Only smooth away from the asphalt.
    missing=~np.isfinite(elev)
    dist,indices=distance_transform_edt(missing,sampling=1/scale[::-1],return_indices=True)
    heights=elev[tuple(indices)]
    smoothed=gaussian_filter(heights,scale[::-1]*3)
    heights+=(smoothed-heights)*np.clip(dist/4,0,1)
    heights=gaussian_filter(heights,scale[::-1]*.85)
    def values(p):
        x,y=np.clip(np.rint(p*scale+[768,384]),0,[1535,767]).astype(int).T
        return heights[y,x]
    border=(bounds+10)*np.array([[-1,-1],[-1,1],[1,-1],[1,1]])
    # Keep both edges of the racing line when simplifying steep switchbacks.
    direction=np.gradient(path,axis=0)
    normal=direction[:,::-1]*[1,-1]/np.linalg.norm(direction,axis=1)[:,None]
    candidates=np.vstack((border,path,path+normal*3,path-normal*3,
                          np.column_stack(np.where(~missing[::8,::8]))[:,::-1]*8/scale-[768,384]/scale))
    samples=values(candidates)
    if level==14:
        # The short connector crosses the full route several metres above it.
        # Keep the lower lane in the single-surface approximation.
        dense=np.linspace(path[:-1],path[1:],20).reshape(-1,2)
        altitude=np.linspace(ref[:-1],ref[1:],20).ravel()
        distance,index=cKDTree(dense).query(candidates)
        weight=np.clip((11-distance)/6,0,1)
        samples+=weight*(altitude[index]-samples)
    # Add vertices where the triangulated height deviates most from the source.
    chosen=list(range(4))+list(range(4,204,3))
    while True:
        p=candidates[chosen];y=samples[chosen]
        tri=Delaunay(p);fit=LinearNDInterpolator(tri,y)
        if len(p)>=379:break
        error=np.abs(fit(candidates)-samples)
        error[4:205]*=4
        error[205:607]*=2.5
        d=cKDTree(p).query(candidates)[0]
        score=(error+.001*d)*np.clip(d/3,0,1)
        for i in np.argsort(score)[::-1]:
            if d[i]<.6:continue
            chosen.append(i)
            d=np.minimum(d,np.linalg.norm(candidates-candidates[i],axis=1))
            if len(chosen)>=min(len(p)+16,379):break
        if len(p)==len(chosen):break
    q=np.rint(np.column_stack((p[:,0],y,p[:,1]))*64)
    assert abs(q).max()<32768
    tri=Delaunay(q[:,[0,2]]/64)
    fit=LinearNDInterpolator(tri,q[:,1]/64)
    f=tri.simplices
    print('3D:',len(f),'triangles; range',np.round([y.min(),y.max()],2),'route MAE',round(abs(fit(path)-ref).mean(),3),flush=True)
    assert len(f)<=800 and np.isfinite(fit(path)).all()
    if level==14:assert abs(fit(path)-ref).max()<.8
    rng=np.random.default_rng(level)
    trees=[]
    for x,z in rng.uniform(-bounds-9,bounds+9,(16000,2)):
        u,v=np.rint([x,z]*scale+[768,384]).astype(int)
        if 0<=u<1536 and 0<=v<768 and dist[v,u]<6:continue
        if any((x-a)**2+(z-b)**2<33 for a,b in trees):continue
        trees.append((x,z))
        if len(trees)==128:break
    assert len(trees)==128
    t=np.array(trees)
    plants=np.column_stack((t[:,0],fit(t)-.4,t[:,1]))
    # A checkerboard baked into a kilometre-wide image breaks into pixels.
    # Attach a 13x3 grid to the fitted road, after all collision triangles.
    tangent=direction[0]/np.linalg.norm(direction[0])
    stripe=np.array([path[0]+normal[0]*i*.72+tangent*j*.72 for i in range(-6,7) for j in range(3)])
    faces=list(f.astype('i8')@[1,512,262144])
    for i in range(12):
        for j in range(2):
            a=len(q)+3*i+j
            for b,c in ((a+3,a+4),(a+4,a+1)):
                faces.append(a+(b<<9)+(c<<18)+((1+(i+j)%2)<<27))
    q=np.vstack((q,np.rint(np.column_stack((stripe[:,0],fit(stripe)+.026,stripe[:,1]))*64)))
    assert len(q)<=420 and len(faces)<=800 and np.isfinite(q).all() and abs(q).max()<32768
    size=len(faces)
    faces=np.array(faces,'<u4').tobytes().ljust(3200,b'\0')
    return (struct.pack('<HH',len(q),size)+q.astype('<i2').tobytes().ljust(2520,b'\0')+
            faces+np.rint(plants*64).astype('<i2').tobytes()).ljust(6556,b'\0')

def circuit(apk,title,card,level,key,meshes):
    xyz=line(apk,key);path=xyz[:,[0,2]]
    rot=np.array([[0,1],[-1,0]]) if np.ptp(path[:,0])<np.ptp(path[:,1]) else np.eye(2)
    path=path@rot
    center=(path.min(0)+path.max(0))/2;path-=center
    bounds=np.ptp(path,axis=0)*.5+17
    scale=[768,384]/(bounds+[2,2])
    def pixel(x):return x*scale+[768,384]
    rgb=np.zeros((768,1536,3),'u1')
    rgb[:]=[179,156,120] if level==12 else [127,153,80]
    road=np.zeros(rgb.shape[:2],bool)
    elev=np.full(road.shape,np.nan)
    seen=set()
    def layer(obj):
        name=obj.read().m_GameObject.deref().peek_name().lower()
        if 'grass' in name and 'ground' in name:return 0
        if name.startswith('skid') and 'wall' not in name:return 2
        return 1
    images={}
    for obj in sorted(apk.objects('level'+str(level),'MeshRenderer'),key=layer):
        r=obj.read();g=r.m_GameObject.read()
        kind=layer(obj)
        if kind==1 and g.m_Name not in meshes.split():continue
        h=MeshHandler(next(x.component.read().m_Mesh.read() for x in g.m_Component if x.component.type.name=='MeshFilter'))
        h.process();v=np.array(h.m_Vertices)
        if not r.m_StaticBatchInfo.subMeshCount:
            m=silvia.matrix(g.m_Component[0].component)
            v=v@m[:3,:3].T+m[:3,3]
        pts=pixel(v[:,[0,2]]@rot-center)
        uv=np.array(h.m_UV0)
        ref=dict(r.m_Materials[0].read().m_SavedProperties.m_TexEnvs)['_MainTex'].m_Texture
        name=ref.deref().peek_name()
        if name not in images:images[name]=np.asarray(ref.read().image.convert('RGBA'))
        img=images[name]
        if kind==1:seen.add(g.m_Name)
        for tri in h.get_triangles()[r.m_StaticBatchInfo.firstSubMesh]:
            ids=list(tri);hit=samples(pts[ids],1536,768)
            if hit is None:continue
            y,x,b=hit;u,t=(b@uv[ids]).T
            color=img[((1-t)*len(img)).astype(int)%len(img),(u*img.shape[1]).astype(int)%img.shape[1]]
            if kind==0:
                rgb[y,x]=color[:,:3]*.9+[12,16,8]
                continue
            if kind==2:
                rgb[y,x]=rgb[y,x]*(1-np.minimum(color[:,3:]/154,.29)*road[y,x,None])
                continue
            rgb[y,x]=np.clip(color[:,:3]*.81+[39,40,43],0,255)
            road[y,x]=True
            elev[y,x]=b@v[ids,1]
    assert seen,(level,meshes)
    px=pixel(path).astype(int)
    print(title,seen,'route on mesh',road[px[:,1],px[:,0]].sum(),'bounds',bounds.round(),flush=True)
    # Fill short gaps in narrow strips, including the 501 -> 201 point conversion.
    strip=Image.new('L',(1536,768))
    draw=ImageDraw.Draw(strip)
    draw.line(list(map(tuple,px)),fill=1,width=max(6,round(min(scale)*5)),joint='curve')
    fill=np.asarray(strip).astype(bool)&~road
    rgb[fill]=[153,158,161];road|=fill
    # Bake directional light into the ground in world units before quantization.
    from scipy.ndimage import gaussian_filter
    valid=np.isfinite(elev)
    sigma=scale[::-1]*1.6
    smooth=gaussian_filter(np.nan_to_num(elev),sigma)/np.maximum(.001,gaussian_filter(valid.astype(float),sigma))
    gz,gx=np.gradient(smooth,1/scale[1],1/scale[0])
    rgb[road]=np.clip(rgb[road]*np.clip(1+.5*gx[road]-.32*gz[road],.80,1.16)[:,None],0,255)
    edge=np.asarray(Image.fromarray(road.astype('u1')).filter(ImageFilter.MinFilter(3)))==0
    border=edge&road
    rgb[border]=rgb[border]*.42+np.array([244,240,219])*.58
    # Prefilter sub-texel road markings once before VQ, never during a frame.
    smooth=np.asarray(Image.fromarray(rgb).filter(ImageFilter.GaussianBlur(.52)))
    rgb[road]=smooth[road]
    tangent=np.gradient(path,axis=0);tangent/=np.linalg.norm(tangent,axis=1)[:,None]
    normal=tangent[:,::-1]*[1,-1]
    idx,palette=surface_colors(rgb,road)
    pal=np.array(palette).reshape(-1,3)
    tex=compress(idx,palette,rgb,road,'route'+str(level))
    # Sample outside the road; the same short barrier edges drive rendering and impacts.
    cones=[];blocks=[]
    for i in range(0,200,2):
        for sign in (-1,1):
            for d in np.arange(4,17,.5):
                p=path[i]+normal[i]*d*sign
                x,y=pixel(p).astype(int)
                if road[y,x]:continue
                if np.min(np.linalg.norm(path-p,axis=1))<3.6:break
                if i%6==0:cones.append(p)
                elif i%4==0 and len(blocks)<64:
                    u=tangent[i]*1.7
                    if all(not road[y,x] for x,y in pixel(np.array([p-u,p+u])).astype(int)):
                        blocks.append([*(p-u),*(2*u)])
                break
    return path,cones,blocks,tex,pal,bounds,scale,terrain(elev,scale,bounds,path,xyz[:,1],level)

def build():
    apk=Package();tables={}
    layouts(apk,lambda kind,name,values:tables.update({name:np.asarray(values)}))
    header=(work/'course.h').read_text()
    base=int(re.search(r'#define groundOffset (\d+)',header)[1])
    ui=(work/'ui.dat').read_bytes()
    surfaces=list(map(int,re.findall(r'\d+',header.split('surface[]={')[1].split('};')[0])))
    cards=bytearray()
    sprites={o.peek_name():o for f in apk.files.values() for o in f.objects.values() if o.type.name=='Sprite' and o.peek_name().startswith('TRACK-')}
    records=[]
    def original(name,kind):
        return np.array(list(map(int,re.findall(r'-?\d+',header.split(name+'[]={')[1].split('};')[0]))),kind).tobytes()
    tires=struct.pack('<HH',420,1008)+original('tiresV','<i2')+original('tiresT','<u4')
    for i in range(4+len(extra)):
        if i<4:
            path=tables['courses'][i]/32
            cones=tables['cones'][slice(*tables['markerStart'][i:i+2])]/32
            blocks=tables['dividers'][slice(*tables['dividerStart'][i:i+2])]/64
            tex=ui[base:base+20480];pal=surfaces;bounds=(112.2,54.5);scale=(6,6)
            geometry=tires
            yaw=math.pi-.055 if i==3 else -math.pi*.5-.035
        else:
            spec=extra[i-4]
            path,cones,blocks,tex,palette,bounds,scale,geometry=circuit(apk,*spec)
            pal=pack(palette);tex=tex.astype('u1').tobytes()
            yaw=math.atan2(*(path[1]-path[0]))
        key='P'+str((2,1,3,4)[i]) if i<4 else spec[1]
        im=sprites['TRACK-'+key].read().image.convert('RGB').resize((72,40),Image.Resampling.LANCZOS)
        im=im.filter(ImageFilter.UnsharpMask(.8,65,3))
        cards.extend(np.asarray(pack(np.asarray(im).reshape(-1,3)),'<u2').tobytes())
        assert len(cones)<=72 and len(blocks)<=64 and len(tex)==20480
        length=np.linalg.norm(np.diff(path,axis=0),axis=1).sum()
        blob=struct.pack('<6fHH16H',*bounds,*scale,yaw,length,len(cones),len(blocks),*pal)
        for pts,k,size in [(path,32,804),(cones,32,288),(blocks,64,512)]:
            q=np.rint(np.array(pts)*k)
            assert not q.size or abs(q).max()<32768
            blob+=q.astype('<i2').tobytes().ljust(size,b'\0')
        assert len(blob)==1664 and len(geometry)==6556
        records.append(blob+geometry+tex)
    assert len(cards)==len(records)*5760
    (work/'circuits.dat').write_bytes(b''.join(records)+cards)
    with (work/'circuits.h').open('w') as f:
        print('#define NTRACKS',len(records),file=f)
        print('static const char *const tracks[]={'+','.join('"'+s+'"' for s in ['DRIFT PARK '+k for k in 'ABCD']+[r[0] for r in extra])+'};',file=f)
        for name,a,b in [('courseCRC',0,8220),('surfaceCRC',8220,None)]:
            print('static const uint32_t '+name+'[]={'+','.join(str(zlib.crc32(r[a:b]))+'u' for r in records)+'};',file=f)

def append():
    h=work/'fleet.h';text=h.read_text().split('// extra circuits')[0]
    base=int(re.search(r'#define (?:BASE_SIZE|PACK_SIZE) (\d+)',text)[1])
    pak=work/'FRL217.PAK';records=(work/'circuits.dat').read_bytes()
    assert len(records)==16*(28700+5760)
    # Duplicate last and first card to read three neighbours in one SD request.
    cards=records[-16*5760:]
    data=pak.read_bytes()[:base]+records[:-len(cards)]+cards[-5760:]+cards+cards[:5760]
    assert data.startswith(b'FRL217V7')
    pak.write_bytes(data)
    h.write_text(text.replace('#define PACK_SIZE','#define BASE_SIZE')+'// extra circuits\n#define PACK_SIZE '+str(len(data))+'\n')

if __name__=='__main__':
    import sys
    if '--append' not in sys.argv:build()
    if '--export' not in sys.argv:append()
