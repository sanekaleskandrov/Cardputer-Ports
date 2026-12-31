"""Rebind object tracks to their scene hierarchies. Keep the original banks for inspection."""
from actors import *
from assets import Bank,curves
def normalize(p):
    a=p.min((0,1,2));b=p.max((0,1,2))
    return (p-(a+b)*.5)/max(.00001,np.linalg.norm(b-a))
def rigid(owner,tracks,n):
    times=np.linspace(0,max(v[-1,0] for v in tracks.values()),n)
    @lru_cache(None)
    def pose(i):
        key=zlib.crc32(path(i)[len(path(owner))+1:].encode())
        t=tr(i)
        def anim(a,value):
            v=tracks.get((key,a))
            if v is None:return np.tile(value,(n,1))
            return np.stack([np.interp(times,v[:,0],col) for col in v.T[1:]],1)
        m=np.tile(np.eye(4),(n,1,1))
        m[:,:3,3]=anim(1,xyz(t.m_LocalPosition))
        m[:,:3,:3]=Rotation.from_quat(anim(2,quat(t.m_LocalRotation))).as_matrix()*anim(3,xyz(t.m_LocalScale))[:,None,:]
        return m if i==owner else pose(parent(i))@m
    points=[];colors=[]
    candidates=[(i,t,r)for i,t,r in instances if (t[0]==2 or i==2740) and (i==owner or path(i).startswith(path(owner)+'/'))]
    if owner==2082:candidates=[q for q in candidates if active(q[0])]
    if owner==1663:candidates=[q for q in candidates if name(q[0]).startswith('GarageDoorDel')]
    if len(candidates)>36:return
    for i,t,r in candidates:
        v,u,parts,_=mesh(t)
        m=pose(i)
        for j,part in enumerate(parts):
            if j>=len(r.m_Materials) or not len(part):continue
            ref=r.m_Materials[j];tx=mat(ref.m_PathID)[0] if ref.m_FileID==2 else 0
            f,col=surface(v,u,part,tx,max(20,1450//(len(candidates)*len(parts))))
            points.append((v@m[:,:3,:3].transpose(0,2,1)+m[:,None,:3,3])[:,f])
            colors.append(col)
    if not points:return
    pts=np.concatenate(points,1);cols=np.concatenate(colors)
    if np.max(np.ptp(pts,axis=0))<1e-6:return
    return pts,cols
def build():
    global instances
    instances=list(renderers())
    owners={}
    for i in objects:
        q=component(i,'Animation')
        if q:
            for p in q.m_Animations:owners.setdefault(p.m_PathID,i)
    skins={10175:[1305,1306,1424,1516],10156:[1327,1328,1331,1333,1351,1352,1431,1453,1483,1484,1502,1503,1504,1507,1508,1510,1511,1512,1513,1514],
           10159:[1423,1490,1498,1501],10178:[1448,1449],10157:[1486,1487,1488,1499],10166:[1493,1496],10163:[1382,1383,1384]}
    skins.update({10169:[1402,1403,1404],10174:[1307,1308,1309,1310,1481],10176:[1482,1515]})
    catalog=json.loads((root/'catalog.json').read_text('utf8'))
    out=Bank('exhibit');mapping=[]
    for row in catalog['AnimationClip']:
        i=row['id'];result=None;n=14
        if row['file']=='sharedassets3.assets' and i==19:
            tracks,dur=curves(load('sharedassets3.assets').objects[19].read())
            result=skin(10156,i,n,tracks={f'{p}_{a}':v for (p,a),v in tracks.items()})
        if row['file']=='sharedassets2.assets':
            sid=next((k for k,v in skins.items()if i in v),None)
            if sid:
                try:result=skin(sid,i,n)
                except AssertionError:print('unbound',i)
            if i in (1387,1388,1389,1390,1384,1453):
                sid,clip,scale=(10157,1487,1) if i<1391 and i!=1384 else (10163,1382,4) if i==1384 else (10156,1483,1)
                pts,col=skin(sid,clip,n)
                track=curves(lib.objects[i].read())[0][0,1]
                move=np.stack([np.interp(np.linspace(0,track[-1,0],n),track[:,0],v) for v in track.T[1:]],1)
                result=pts*scale+move[:,None,None,:],col
            if result is None and i in owners:
                tracks,dur=curves(lib.objects[i].read())
                result=rigid(parent(818) if i==1497 else owners[i],tracks,n)
        if result is None:
            mapping.append('tracks');out.add(bytes(8));continue
        pts,col=result
        packets=[packet(v,col[:2976]) for v in normalize(pts[:,:2976])]
        out.add(struct.pack('<II',len(packets[0]),n)+b''.join(packets))
        mapping.append('3D')
    print(Counter(mapping),flush=True)
    with (dest/'models.bin').open('rb') as src:
        for j,row in enumerate(catalog['Mesh']):
            src.seek(8*j);off,length=struct.unpack('<II',src.read(8))
            src.seek(off+44);nv=row['vertices'];nf=row['triangles']
            v=np.frombuffer(src.read(nv*6),'<i2').reshape(-1,3)/16384
            uv=np.frombuffer(src.read(nv*4),'<i2').reshape(-1,2)/512
            faces=np.frombuffer(src.read(nf*6),'<u2').reshape(-1,3)
            if not nf:out.add(bytes(8));continue
            f,col=surface(v,uv,faces,row['texture'],2750)
            pts=v[f];norm=np.cross(pts[:,1]-pts[:,0],pts[:,2]-pts[:,0])
            shade=.48+.65*np.abs(norm@np.array([.22,.65,-.72]))/np.maximum(np.linalg.norm(norm,axis=1),1e-12)
            col=(np.minimum(31,(col>>11)*shade).astype('<u2')<<11)|(np.minimum(63,((col>>5)&63)*shade).astype('<u2')<<5)|np.minimum(31,(col&31)*shade).astype('<u2')
            b=packet(pts[:2976],col[:2976]);out.add(struct.pack('<II',len(b),1)+b)
    out.close()
    (root/'exhibit.json').write_text(json.dumps(mapping),'utf8')
if __name__=='__main__':build()
