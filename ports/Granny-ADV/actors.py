"""Bake Unity bone animation and rigid attachments into compact, rotatable 3D poses."""
from scene import *
import zlib
from scipy.spatial import cKDTree
import fast_simplification as fs
@lru_cache(None)
def image(tex):
    return np.asarray(Image.open(work/f'textures/{tex}.png').convert('RGB'))[::-1]
def surface(v,uv,f,tex,limit):
    colors=image(tex) if tex else np.full((1,1,3),138)
    if len(f)>limit:
        _,ix,remap=np.unique(np.round(v,6),axis=0,return_index=True,return_inverse=True)
        p,g=fs.simplify(v[ix].astype('d'),np.int32(remap[f]),target_count=limit)
        a=ix[cKDTree(v[ix]).query(p)[1][g]]
        orig=f[cKDTree(v[f].mean(1)).query(p[g].mean(1))[1]]
    else:a=orig=f
    u,w=(uv[orig].mean(1)%1).T
    h,b=colors.shape[:2]
    r,g,bl=np.minimum(255,colors[(w*h).astype(int),(u*b).astype(int)].astype('i')*11//10+5).T
    return a,((r>>3)<<11|(g>>2)<<5|(bl>>3)).astype('<u2')
def skin(sid,clip,frames,theme=0,tracks=None):
    r=get(sid);obj=r.m_GameObject.m_PathID;rootID=parent(obj)
    if tracks is None:tracks=np.load(work/f'clip{clip}.npz')
    times=np.linspace(0,max(v[-1,0] for v in tracks.values()),frames)
    muscles={b.attribute:j for j,b in enumerate(lib.objects[clip].read().m_ClipBindingConstant.genericBindings)} if sid in (10174,10176) else {}
    used=set()
    @lru_cache(None)
    def pose(i):
        if i==rootID:return np.tile(np.eye(4),(frames,1,1))
        assert i
        key=path(i)[len(path(rootID))+1:]
        h=zlib.crc32(key.encode())
        if clip in (1327,1328,1331,1333,19) and key.startswith('SlendrinaMom/'):
            h=zlib.crc32(key.split('/',1)[1].encode())
        t=tr(i)
        def anim(a,value):
            key=f'{h}_{a}'
            if key not in tracks:return np.tile(value,(frames,1))
            used.add(key);v=tracks[key]
            return np.stack([np.interp(times,v[:,0],col) for col in v.T[1:]],1)
        m=np.tile(np.eye(4),(frames,1,1))
        m[:,:3,3]=anim(1,xyz(t.m_LocalPosition))
        rot=Rotation.from_quat(anim(2,quat(t.m_LocalRotation)))
        if sid in (10174,10176):
            # Approximate Unity's humanoid muscle limits on the two seasonal rigs.
            joint=name(i).split(':')[-1].lower().replace('01','1').replace('02','2')
            groups={'spine':(0,1,2),'spine1':(3,4,5),'spine2':(6,7,8),'neck':(9,10,11),'head':(12,13,14)}
            for side,start,arm in [('left',21,37),('right',29,46)]:
                for kind,idx in [('upleg',(start,start+1,start+2)),('leg',(start+3,-1,start+4)),('foot',(start+5,-1,start+6)),('shoulder',(arm,arm+1,-1)),('arm',(arm+2,arm+3,arm+4)),('forearm',(arm+5,-1,arm+6)),('hand',(arm+7,arm+8,-1))]:
                    groups[side+kind]=idx
            if joint in groups:
                def muscle(k):
                    if k<0:return np.zeros(frames)
                    key=str(muscles.get(42+k,-1))+'_0'
                    if key not in tracks:return np.zeros(frames)
                    used.add(key);v=tracks[key]
                    return np.interp(times,v[:,0],v[:,1])
                x,y,z=groups[joint];sign=-1 if 'right' in joint else 1
                rot=rot*Rotation.from_euler('xyz',np.stack([muscle(x)*.94,muscle(z)*sign*.55,muscle(y)*sign*.68],axis=1))
        m[:,:3,:3]=rot.as_matrix()*anim(3,xyz(t.m_LocalScale))[:,None,:]
        return pose(parent(i))@m
    v,uv,parts,h=mesh(pp(r.m_Mesh))
    bind=np.array([[[getattr(q,f'e{i}{j}') for j in range(4)]for i in range(4)] for q in h.src.m_BindPose])
    bones=np.stack([pose(get(p.m_PathID).m_GameObject.m_PathID) for p in r.m_Bones],1)@bind
    weights=np.asarray(h.m_BoneWeights)
    bi=np.asarray(h.m_BoneIndices).astype(int)
    vs=np.array([np.einsum('nk,nkij,nj->ni',weights,b[bi,:3],np.c_[v,np.ones(len(v))]) for b in bones])
    tex=mat(r.m_Materials[0].m_PathID)[0]
    if sid==10156:tex=[907,678,357,711][theme]
    f,col=surface(v,uv,parts[0],tex,1730 if sid==10156 else 2450)
    points=[vs[:,f]];colors=[col]
    if sid==10156:
        for i in [612,1209,1335,2357,2440]+([2537,2727,2957] if theme==1 else [2220,2269,2711] if theme==2 else [2220]):
            m=pose(i)
            vv,u,faces,_=mesh(pp(component(i,'MeshFilter').m_Mesh))
            tx=mat(component(i,'MeshRenderer').m_Materials[0].m_PathID)[0]
            ff,cc=surface(vv,u,faces[0],tx,110 if i!=612 else 192)
            if i==2440:cc[:]=65535 if theme!=3 else 0xf800
            points.append((vv@m[:,:3,:3].transpose(0,2,1)+m[:,None,:3,3])[:,ff])
            colors.append(cc)
    pts=np.concatenate(points,1);cols=np.concatenate(colors)
    print(clip,'tracks',len(used),'tri',len(cols),'bounds',pts.min((0,1,2)).round(3),pts.max((0,1,2)).round(3),flush=True)
    assert len(used)>0
    if sid==10156:
        pts*=.0203708
    else:
        pts-=np.array([0,pts[...,1].min(),0])
        pts/=np.ptp(pts,axis=(0,1,2)).max()
    return pts,cols
def packet(pts,col):
    low=pts.min((0,1));hi=pts.max((0,1));step=np.maximum(.000001,(hi-low)/255)
    data=np.empty((len(col),11),'u1')
    data[:,:9]=np.rint((pts-low)/step).astype('u1').reshape(-1,9)
    data[:,9:]=col.view('u1').reshape(-1,2)
    assert len(data)<=2976
    return struct.pack('<I6f',len(col),*low,*step)+data.tobytes()
def clothes():
    v,uv,parts,h=mesh((2,1059))
    f,_=surface(v,uv,parts[0],907,1730)
    assert len(f)<=1730
    src=parts[0]
    original=src[cKDTree(v[src].mean(1)).query(v[f].mean(1))[1]]
    # Per-corner UVs keep the seams of the Unity atlas after the LOD weld.
    mapping=[]
    for tri,ref in zip(f,original):
        a,b,c=v[ref]
        vw=np.linalg.lstsq(np.stack([b-a,c-a],1), (v[tri]-a).T,rcond=None)[0].T
        mapped=uv[ref[0]]+vw@(uv[ref[1:]]-uv[ref[0]])
        dist=np.linalg.norm(v[tri,None]-v[ref],axis=2)
        if np.max(np.abs(vw))>2.5:mapped=uv[ref][dist.argmin(1)]
        mapping.append(mapped)
    texcoords=np.rint(np.clip(mapping,0,1)*111).astype('u1')
    with (dest/'skin.bin').open('wb') as out:
        out.write(struct.pack('<I',len(f)))
        out.write(texcoords.tobytes())
        for tx in [907,678,357,711]:
            pic=Image.fromarray(image(tx)).resize((112,112),Image.Resampling.LANCZOS).quantize(256)
            palette=np.zeros((256,3),'u2')
            colors=np.array(pic.getpalette()).reshape(-1,3)
            palette[:len(colors)]=np.minimum(255,colors*.89+3)
            r,g,b=palette.T
            out.write(((r>>3)<<11|(g>>2)<<5|(b>>3)).astype('<u2').tobytes()+pic.tobytes())
    print('skin triangles',len(f))
def build():
    rows=[];items=[]
    with (dest/'actors.bin').open('wb') as out:
        def add(pts,colors):
            packets=[packet(v,colors) for v in pts]
            rows.append((out.tell(),len(packets[0]),len(packets)))
            for b in packets:out.write(b)
        for theme in range(4):
            for clip,n in [(1484,12),(1483,16),(1508,14),(1512,12),(1513,12),(1514,12)]:
                add(*skin(10156,clip,n,theme))
        for sid,clip in [(10159,1423),(10159,1501),(10157,1488),(10157,1487),(10166,1493),(10163,1382),(10175,1424),(10175,1305)]:
            add(*skin(sid,clip,14))
        catalog=json.loads((root/'catalog.json').read_text('utf8'))
        for mid in [1023,1061,1006,1041,1057,1060,995,1234,1078,1229,1052,1238,951,1042,954,1053,1025,1071,1027,1070,1049,1009,1094,1111,1029,1146,1112,1086,1122,1011,1201,983,1000,1004]:
            v,uv,fs,_=mesh((2,mid))
            tx=next(o['texture'] for o in catalog['Mesh'] if o['id']==mid)
            f,col=surface(v,uv,np.vstack(fs),tx,450)
            p=(v-(v.min(0)+v.max(0))*.5)/np.ptp(v,axis=0).max()
            items.append(len(rows));add(p[f][None],col)
    (root/'frames.inc').write_text('constexpr Frame frames[]={\n'+''.join('{%d,%d,%d},\n'%r for r in rows)+'};\n','utf8')
if __name__=='__main__':
    clothes()
    if '--skin' not in sys.argv:build()
