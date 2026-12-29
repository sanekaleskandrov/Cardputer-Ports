"""Extract build 217 wheel geometry, tyre records and engine curves."""
from assets import np,struct,mesh_data

def export(apk,table,out):
    def data(name):return apk.resources['data/db/'+name].deref().get_raw_data()
    def string(d,p):
        n=struct.unpack_from('<I',d,p)[0]
        return d[p+4:p+4+n].decode(),p+4+((n+3)&~3)
    colors=data('colors')
    assert struct.unpack_from('<I',colors,40)[0]==44
    table('uint16_t','paints',[(r>>3)*2048+(g>>2)*32+(b>>3)
          for r,g,b in (colors[i:i+3] for i in range(52,932,20))])
    d=data('tires');p=44
    names=[];params=[]
    for _ in range(9):
        name,p=string(d,p+4)
        _,p=string(d,p+8)
        params.append(struct.unpack_from('<II',d,p))
        _,p=string(d,p+8)
        p+=28
        names.append(name.upper().replace('\xa0',' '))
    assert p==len(d)
    table('uint8_t','rubber',params)
    print('static const char *const compounds[]={'+','.join('"'+s+'"' for s in names)+'};',file=out)
    engines=[]
    keysDB=[k.split('/')[-1] for k in apk.resources if k.startswith('data/db/_engines/')]
    for key in keysDB:
        d=data('_engines/'+key)
        p=d.index(struct.pack('<f',1000))
        base,peak,_,idle,maximum,_,n=struct.unpack_from('<5fii',d,p-12)
        assert 4<=n<=9 and 6000<=maximum<=9000
        keys=np.frombuffer(d,'<f4',count=7*n,offset=p+16).reshape(n,7)
        # Unity AnimationCurve: Hermite interpolation with in/out tangents.
        vals=[]
        for t in np.linspace(0,1,33):
            i=max(0,min(n-2,np.searchsorted(keys[:,0],t)-1))
            a,b=keys[i:i+2]
            h=b[0]-a[0];u=(t-a[0])/h
            vals.append(round(160*((1-u)**2*((1+2*u)*a[1]+h*u*a[3])+u*u*((3-2*u)*b[1]+h*(u-1)*b[2]))))
        assert min(vals)>0 and max(vals)<256
        engines.append([base,peak,maximum,*vals])
    table('uint16_t','motors',engines)
    names=['WHEEL_TIRE_M_RING1','WHEEL_TIRE_M_SIDE_N','WHEEL_BRAKE_DISC']
    meshes={o.peek_name():o for f in apk.files.values() for o in f.objects.values()
            if o.type.name=='Mesh' and o.peek_name() in names}
    vertices=[];faces=[];offsets=[]
    for i,name in enumerate(names):
        v,t=mesh_data(meshes[name].read())
        if name.startswith('RIM'):
            v[:,:2]*=.224/np.linalg.norm(v[:,:2],axis=1).max()
            v[:,2]+=.144-v[:,2].max()
        scale=128 if name.startswith('SPOILER') else 360
        q=np.rint(v*scale).astype(int)
        assert abs(q).max()<=127
        pts,ids=np.unique(q[t].reshape(-1,3),axis=0,return_inverse=True)
        assert len(pts)<=420,(name,len(pts))
        a,b,c=v[t].transpose(1,0,2)
        n=np.cross(b-a,c-a)
        n/=np.maximum(.00001,np.linalg.norm(n,axis=1,keepdims=True))
        shade=np.clip(np.rint(9+20*abs(n[:,2])+n[:,0]*3),4,32)
        offsets.append([len(vertices),len(faces)])
        tri=ids.reshape(-1,3)
        flags=((tri>>8)@[32,64,128])+(shade.astype(int)-1)
        vertices.extend(pts);faces.extend(np.column_stack([tri&255,flags]))
    offsets.append([len(vertices),len(faces)])
    table('int8_t','kitV',vertices)
    table('uint8_t','kitT',faces)
    table('uint16_t','kitOffsets',offsets)
    print('Accessories',len(vertices),len(faces))
