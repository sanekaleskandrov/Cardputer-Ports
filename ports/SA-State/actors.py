"""Bake SA's ANP3 skeleton tracks to pose banks and assemble vehicle atomics."""
from assets import *
from scipy.spatial import cKDTree
import fast_simplification as simplify

def clips(d=None):
    if d is None:d=read('anim/ped.ifp')
    assert d[:4]==b'ANP3'
    pos=36
    for _ in range(struct.unpack_from('<I',d,32)[0]):
        name=text(d[pos:pos+24])
        n,size,_=struct.unpack_from('<3I',d,pos+24)
        pos+=36
        tracks={}
        for _ in range(n):
            kind,num,bone=struct.unpack_from('<III',d,pos+24)
            pos+=36
            stride={3:5,4:8}[kind]
            tracks[bone]=array(d,'<i2',num*stride,pos).reshape(num,stride).astype(float)
            pos+=num*stride*2
        yield name,tracks

def reduce(v,f,budget):
    p,ids=np.unique(v.round(5),axis=0,return_inverse=True)
    if len(f)<=budget:return p,ids[f],np.arange(len(f))
    a,b=simplify.simplify(p.astype(float),ids[f].astype('i4'),target_count=budget)
    src=cKDTree(v[f].mean(1)).query(a[b].mean(1))[1]
    return a,b,src

def sample(im,uv):
    if im is None:return np.tile([123,76,54],(len(uv),1))
    x,y=np.floor((uv%1)*im.size).astype(int).T
    return np.asarray(im.convert('RGB'))[y%im.height,x%im.width]

def skin(blob,im,budget):
    g=geometries(blob)[0]
    v,f,uv,_,_,_=geometry(g)
    s=sub(sub(g,3),0x116)
    offset=4+s[1]
    ids=array(s,'u1',4*len(v),offset).reshape(-1,4)
    weight=array(s,'<f4',4*len(v),offset+len(v)*4).reshape(-1,4)
    inv=array(s,'<f4',16*s[0],offset+len(v)*20).reshape(-1,4,4).transpose(0,2,1).copy()
    inv[:,3,:]=[0,0,0,1]
    bones=list(frames(blob))
    links=struct.iter_unpack('<III',bones[1][3][20:20+s[0]*12])
    mapping={i:j for i,j,_ in links}
    verts,tris,src=reduce(v,f,budget)
    near=cKDTree(v).query(verts)[1]
    coords=np.column_stack([verts,np.ones(len(verts))])
    # Average within the source triangle rather than picking a single dark texel.
    triUV=uv[f[src]]
    center=triUV.mean(1)
    rgb=np.mean([sample(im,center),*[sample(im,.6*center+.4*pt) for pt in triUV.transpose(1,0,2)]],axis=0)
    rgb=255*np.power(rgb/255,.86)
    def pose(track,phase):
        joint=[]
        matrix=np.zeros_like(inv)
        for local,parent,_,h in bones:
            local=local.copy()
            bone=struct.unpack_from('<I',h,4)[0] if h else -1
            if bone in track:
                seq=track[bone]
                t=phase*seq[-1,4]
                j=min(len(seq)-1,np.searchsorted(seq[:,4],t))
                lo,hi=seq[max(j-1,0)],seq[j]
                frac=(t-lo[4])/max(1,hi[4]-lo[4])
                q=lo[:4]*(1-frac)+hi[:4]*frac*(-1 if lo[:4]@hi[:4]<0 else 1)
                local[:3,:3]=rot(q)
                if bone==0:local[:3,3]=0
            joint.append(joint[parent]@local if parent>=0 else np.eye(4))
            if bone in mapping:
                slot=mapping[bone]
                matrix[slot]=joint[-1]@inv[slot]
        xyz=np.einsum('nkij,nj,nk->ni',matrix[ids[near]],coords,weight[near])[:,:3]
        return xyz,tris,rgb
    return pose

@lru_cache(None)
def vehicle_tiles():
    return dict(textures(read('models/generic/vehicle.txd')))

@lru_cache(64)
def tile16(image_id):
    im=images[image_id].resize((16,16),Image.Resampling.LANCZOS)
    pal=im.convert('RGB').quantize(15,dither=Image.Dither.NONE)
    ids=np.asarray(pal)+1
    rgb=np.zeros(48,int)
    p=pal.getpalette()[:45]
    rgb[3:3+len(p)]=p
    r,g,b=rgb.reshape(-1,3).T
    return (ids[:,::2]|(ids[:,1::2]<<4)).tobytes()+(((r>>3)<<11)|((g>>2)<<5)|(b>>3)).astype('<u2').tobytes()

images=[None]
def car(model='greenwoo',paint=(28,143,89),secondary=(45,45,45),dictionary=None):
    b=world[model+'.dff']
    maps=vehicle_tiles()|txd(dictionary or model)
    tile16.cache_clear()
    images[1:]=[]
    slots={}
    gs=geometries(b)
    mats=[];names=[]
    for local,parent,name,_ in frames(b):
        mats.append(mats[parent]@local if parent>=0 else local)
        names.append(name)
    for _,a in chunks(sub(b,16),20):
        frame,index=struct.unpack_from('<ii',sub(a,1))
        name=names[frame]
        if '_vlo' in name or name.startswith(('moving_rotor','moving_prop')):continue
        broken=name.endswith('_dam')
        stem=name.rsplit('_',1)[0]
        zone=0
        if name.endswith(('_dam','_ok')) and stem+'_dam' in names and stem+'_ok' in names:
            zone={'door_lf':4,'door_rf':8,'door_lr':16,'door_rr':32,'bonnet':64,
                  'boot':128,'windscreen':256,'wing_lf':512,'wing_rf':1024}.get(
                  stem,2 if 'rear' in stem or stem in ('plate','exhaust') else 1)
        if broken and not zone:continue
        p,f,uv,mi,m,_=geometry(gs[index])
        if not len(f):continue
        v,tri,src=reduce(p,f,44 if name=='wheel' else 390 if name=='chassis' else 95 if name.startswith('wheel_') else 56)
        rgb=[]
        for tex,color in m:
            layer=0
            atlas=0
            if color==[60,255,0]:color=paint;layer=1
            elif color==[255,0,175]:color=secondary;layer=2
            elif 'shatter' in tex or 'glass' in tex:color=[39,62,75]
            elif tex in maps and tex not in ('vehiclegrunge256','vehiclescratch64','vehicleenvmap128','xvehicleenv128'):
                if tex not in slots:slots[tex]=len(images);images.append(maps[tex])
                atlas=slots[tex]
            elif max(color)>200:color=[110,118,123] if 'interior' not in tex else [54,45,43]
            if broken:
                color=[158,179,187] if 'windscreen' in name else [int(c*.68) for c in color]
            rgb.append([*color,layer,.68 if broken else 1.,name=='static_rotor',atlas])
        colors=np.array(rgb)[mi[src]]
        suv=np.nan_to_num(uv[f[src]],nan=0.,posinf=0.,neginf=0.)
        for key in np.unique(colors[:,6].astype(int)):
            if not key:continue
            mask=colors[:,6]==key
            coords=suv[mask]
            center=coords.mean(1)
            samples=np.mean([sample(images[key],center*.6+pt*.4) for pt in coords.transpose(1,0,2)],axis=0)
            colors[mask,:3]=samples*np.maximum(.3,colors[mask,:3]/255)
        colors=np.column_stack([colors,suv.reshape(-1,6),np.full(len(suv),zone.bit_length()+16*broken)])
        for i in ([i for i,n in enumerate(names) if n.startswith('wheel_')] if name=='wheel' else [frame]):
            mat=mats[i]
            yield (v@mat[:3,:3].T+mat[:3,3],tri,colors),zone,broken

def shell(parts,mask,lights,paints):
    pieces=[piece for piece,zone,broken in parts if mask or not broken]
    v=np.concatenate([p for p,t,c in pieces]);idx=0;faces=[];cols=[]
    for p,t,c in pieces:
        faces.append(t+idx);cols.append(c);idx+=len(p)
    original=v;faces=np.concatenate(faces)
    if mask:
        # Never weld a dented panel to its intact counterpart: nearby
        # triangles have different visibility even at coincident vertices.
        broken=np.concatenate(cols)[:,13]>=16
        def compact(which,budget):
            ids=np.flatnonzero(which)
            vertices,tri=np.unique(faces[ids],return_inverse=True)
            a,b,c=reduce(v[vertices],tri.reshape(-1,3),budget)
            return a,b,ids[c]
        budget=min(260,max(8,int(broken.sum()*.68)))
        a,b,c=compact(~broken,780-budget)
        p,q,r=compact(broken,budget)
        v,t,src=np.vstack([a,p]),np.vstack([b,q+len(a)]),np.concatenate([c,r])
    else:v,t,src=reduce(v,faces,800)
    scale=2048
    while max(np.abs(v[:,:2]).max(),np.ptp(v[:,2]))*scale>=32767:scale//=2
    assert scale>=256
    col=np.concatenate(cols)[src]
    anchors=lights.copy();anchors[:,2]-=v[:,2].min()
    # Fixed tail is present on every variant, so replacing panels keeps the paint job.
    info=struct.pack('<4s6f',b'CAR5',*anchors.flatten())+paints
    data=bytearray(encode([(v,t,col[:,:3])],10624,scale=scale))
    # Store a per-face 2-bit atlas slot above index 0 and three packed UV
    # pairs after the triangle list. Preserve paint layers on respray.
    area=np.linalg.norm(np.cross(v[t[:,1]]-v[t[:,0]],v[t[:,2]]-v[t[:,0]]),axis=1)
    keys=col[:,6].astype(int)
    weight=np.bincount(keys,weights=np.sqrt(area))
    weight[0]=0
    selected=[i for i in weight.argsort()[::-1][:3] if weight[i]>0]
    atlas=b''.join(tile16(i) for i in selected).ljust(480,b'\0')
    offset=4+6*len(v)
    end=offset+8*len(t)
    indices=np.frombuffer(data,'<u2',4*len(t),offset).reshape(-1,4)
    tags=col[:,13].astype('<u2')
    if mask:indices[:,1]|=tags<<11
    slots=np.zeros(len(t),int)
    for i,k in enumerate(selected):slots[keys==k]=i+1
    chosen=np.flatnonzero(slots)
    chosen=np.sort(chosen[(-area[chosen]).argsort()[:(10624-end)//3]])
    if len(chosen):
        before=original[faces[src[chosen]]]
        after=v[t[chosen]].copy()
        order=np.sum((after[:,:,None,:]-before[:,None,:,:])**2,axis=3).argmin(2)
        uv=col[chosen,7:13].reshape(-1,3,2)[np.arange(len(chosen))[:,None],order]
        uv-=np.floor(uv.mean(1,keepdims=True))
        u,w=np.clip(np.rint(uv*15),0,15).astype('u1').transpose(2,0,1)
        data[end:end+3*len(chosen)]=(u|(w<<4)).tobytes()
        indices[chosen,0]|=(slots[chosen]<<14).astype('<u2')
    a,b,c=v[t].transpose(1,0,2)
    normal=np.cross(b-a,c-a)
    light=.72+.40*abs(normal@[.42,.27,.87])/np.maximum(.00001,np.linalg.norm(normal,axis=1))
    index=(col[:,3].astype(int)*64+np.rint(light*col[:,4]*48).astype(int)).astype('u1')
    rotor=np.zeros(1152,'u1')
    rotor[t[col[:,5]>0].ravel()]=1
    flags=np.packbits(rotor,bitorder='little').tobytes()
    available=0
    for tag in range(1,12):
        if tag in tags and tag+16 in tags:available|=1<<(tag-1)
    return ((data+info+index.tobytes()).ljust(11476,b'\0')+atlas+struct.pack('<H',available)).ljust(12062,b'\0')+flags+struct.pack('<H',scale)

def encode(pieces,size,report=False,scale=2048,grounded=True):
    vs=[];ts=[];cs=[];count=0
    for p,t,c in pieces:
        vs.append(p);ts.append(t+count);count+=len(p);cs.append(c)
    v=np.concatenate(vs);f=np.concatenate(ts);rgb=np.concatenate(cs)
    if grounded:v[:,2]-=v[:,2].min()
    a,b,c=v[f].transpose(1,0,2)
    normal=np.cross(b-a,c-a)
    light=.72+.40*abs(normal@[.42,.27,.87])/np.maximum(.00001,np.linalg.norm(normal,axis=1))
    r,g,b=np.clip(rgb*light[:,None],0,255).astype(int).T
    colors=((r>>3)<<11)|((g>>2)<<5)|(b>>3)
    data=struct.pack('<HH',len(v),len(f))+np.rint(v*scale).astype('<i2').tobytes()+np.column_stack([f,colors]).astype('<u2').tobytes()
    if report:print('vertices/faces',len(v),len(f),'bounds',v.min(0).round(2),v.max(0).round(2),'bytes',len(data))
    assert np.isfinite(v).all() and len(v)<=1152 and len(data)<=size and f.max()<len(v)
    return data.ljust(size,b'\0')

def motion():
    """Matched key pairs let the S3 interpolate in the traffic mesh scratch area."""
    data=out/'actors.bin'
    base=182*8192+1024+6*8*4096+27*8192+2048
    old=data.read_bytes()[:base]
    assert len(old)==base
    anim=dict(clips())
    player=img('player')
    bikes=['bmx','choppa','mtb','bikes','bikev','bikeh','biked','wayfarer']
    tracks={n:dict(clips(world[n+'.ifp'])) for n in bikes}
    handling={r[1].lower():list(map(float,r[2:])) for line in read('data/handling.cfg').decode('latin1').splitlines()
              if (r:=line.split()) and r[0]=='!'}
    profiles=[]
    for r in records('data/vehicles.ide',('cars',)):
        if len(r[1].split())==2:r[1:2]=r[1].split()
        if r[3] not in ('bike','bmx'):continue
        cfg=handling[r[4]]
        mats=[];nodes={}
        for mat,parent,name,_ in frames(world[r[1]+'.dff']):
            mats.append(mats[parent]@mat if parent>=0 else mat)
            nodes[name]=mats[-1][:3,3]
        bottom=min(v[:,2].min() for (v,_,_),zone,broken in car(r[1]) if not broken)
        seat=nodes['ped_frontseat']
        vals=[int(r[0]),bikes.index(r[6]),round(cfg[4]),round(cfg[10]),round(-cfg[11]),
              round(cfg[6]*1000),round(cfg[7]*100),round(nodes['wheel_front'][1]*100),
              round(nodes['wheel_rear'][1]*100),round(seat[1]*100),round((seat[2]-bottom)*100)]
        profiles.append('    {'+','.join(map(str,vals))+'}, // '+r[1])
    assert len(profiles)==13
    tmp=data.with_suffix('.new')
    with tmp.open('wb') as fp:
        fp.write(old)
        def clip(track,n,loop=True,rider=False):
            frames=[]
            for i in range(n):
                t=i/(n if loop else max(1,n-1))
                frames.append(encode([part(track,t) for part in actor],12288,grounded=not rider))
            for i,frame in enumerate(frames):
                nv,nf=struct.unpack_from('<HH',frame)
                end=4+6*nv+8*nf
                nxt=frames[(i+1)%n if loop else min(i+1,n-1)]
                pair=frame[:end]+nxt[4:4+6*nv]
                assert len(pair)<=12288,(len(pair),nv,nf)
                fp.write(pair.ljust(12288,b'\0'))
        for shirt,texture in [('vest','vest'),('tshirt','tshirtmaddgrn')]:
            parts=[('head','player_face',146),('hands','hands',84),(shirt,texture,216),
                   ('jeans','jeansdenim',210),('sneaker','sneakerbincblk',96)]
            actor=[skin(player[m+'.dff'],next(iter(clothing(player,t).values())),limit) for m,t,limit in parts]
            for name,n in [('idle_stance',4),('walk_player',12),('run_player',10),('sprint_civi',10),
                           ('jump_launch',3),('jump_glide',4),('jump_land',4),('run_armed',8)]:
                clip(anim[name],n,not name.startswith('jump'))
            for j,name in enumerate(bikes):
                poses=tracks[name]
                def pose(s):return next(v for k,v in poses.items() if k.endswith('_'+s))
                clip(pose('ride'),1,rider=True)
                clip(pose('still'),1,rider=True)
                for s,n in ([('pedal',8),('sprint',8),('bunnyhop',6)] if j<3 else
                            [('left',4),('right',4),('fwd',3),('back',3)]):
                    clip(pose(s),n,s in ('pedal','sprint'),True)
            assert fp.tell()==base+(1+int(shirt=='tshirt'))*207*12288
        for model in ['fam1','fam2','fam3','ballas1','lapd1','wmymech','bmycr','wfyro','swmotr1']:
            actor=skin(world[model+'.dff'],next(iter(txd(model).values())),300)
            for i in range(8):fp.write(encode([actor(anim['run_civi'],i/8)],4096))
    (root/'bikes.inc').write_text('// Generated from handling.cfg, vehicles.ide and DFF frames.\n'+'\n'.join(profiles)+'\n','utf8')
    tmp.replace(data)
    print('Motion: 414 interpolated CJ frames, 72 running pedestrians, 13 bikes',data.stat().st_size)

def gang(fp):
    anim=dict(clips())
    for model in ['bfyri','lsv1','lsv2','lsv3','ogloc','vla1']:
        actor=skin(world[model+'.dff'],next(iter(txd(model).values())),300)
        for i in range(8):
            fp.write(encode([actor(anim['run_civi' if model=='lsv1' else 'walk_civi'],i/8)],4096))
    bike=dict(clips(world['bikes.ifp']))
    for model,pose in [('lsv2','bikes_ride'),('ogloc','bikes_passenger')]:
        actor=skin(world[model+'.dff'],next(iter(txd(model).values())),300)
        fp.write(encode([actor(bike[pose],0)],4096))
    player=img('player')
    for shirt,texture in [('vest','vest'),('tshirt','tshirtmaddgrn')]:
        parts=[('head','player_face',108),('hands','hands',52),(shirt,texture,172),
               ('jeans','jeansdenim',158),('sneaker','sneakerbincblk',76)]
        rider=[skin(player[m+'.dff'],next(iter(clothing(player,t).values())),limit) for m,t,limit in parts]
        fp.write(encode([p(bike['bikes_ride'],0) for p in rider],8192))
    # WALK_doorpartial contains the upper body only. Keep CJ's walking legs.
    door=anim['walk_player'] | anim['walk_doorpartial']
    for shirt,texture in [('vest','vest'),('tshirt','tshirtmaddgrn')]:
        parts[2]=(shirt,texture,172)
        actor=[skin(player[m+'.dff'],next(iter(clothing(player,t).values())),limit) for m,t,limit in parts]
        for i in range(12):
            fp.write(encode([p(door,i/11) for p in actor],8192))
    v,f,*_=geometry(geometries(world['arrow.dff'])[0])
    fp.write(encode([(v.copy(),f,np.tile([255,221,24],(len(f),1)))],2048))

if __name__=='__main__':
    import sys
    if '--motion' in sys.argv:
        motion()
        sys.exit()
    player=img('player')
    parts=[('head','player_face',108),('hands','hands',52),('vest','vest',172),
           ('jeans','jeansdenim',158),('sneaker','sneakerbincblk',76)]
    cj=[skin(player[model+'.dff'],next(iter(clothing(player,tex).values())),limit) for model,tex,limit in parts]
    anim=dict(clips())
    with (out/'actors.bin').open('wb') as fp:
        def player_bank():
            for name,n in [('idle_stance',4),('walk_player',12),('run_player',12),
                           ('bmx_pedal',8),('fighta_1',6),('gun_stand',1)]:
                track=dict(clips(world['bmx.ifp']))[name] if name.startswith('bmx') else anim[name]
                for i in range(n):
                    fp.write(encode((p(track,i/n) for p in cj),8192,i==0))
        player_bank()
        for model in ['fam1','fam2','fam3','ballas1','lapd1','wmymech','bmycr','wfyro','swmotr1']:
            actor=skin(world[model+'.dff'],next(iter(txd(model).values())),300)
            for i in range(8):
                fp.write(encode([actor(anim['walk_civi'],i/8)],4096,i==0))
        pedal=dict(clips(world['bmx.ifp']))['bmx_pedal']
        for model in ['sweet','ryder2','smoke']:
            actor=skin(world[model+'.dff'],next(iter(txd(model).values())),300)
            for i in range(8):
                fp.write(encode([actor(pedal,i/8)],4096,i==0))
        for model in ['ryder2','bmydrug','ballas1','sweet','smoke','emmet']:
            actor=skin(world[model+'.dff'],next(iter(txd(model).values())),300)
            for name in ['walk_civi','fighta_1']:
                for i in range(8):
                    fp.write(encode([actor(anim[name],i/8)],4096,i==0))
        assert fp.tell()==43*8192+24*8*4096
        cj[2]=skin(player['tshirt.dff'],next(iter(clothing(player,'tshirtmaddgrn').values())),172)
        player_bank()
        v,f,uv,_,_,_=geometry(geometries(world['dyn_wine_big.dff'])[0])
        fp.write(encode([(v.copy(),f,sample(txd('cj_bar')['cj_bottle2'],uv[f].mean(1)))],1024))
        gang(fp)
    motion()
    handling={r[0].lower():r for line in read('data/handling.cfg').decode('latin1').splitlines()
              if len(r:=line.split())>20 and r[0][0].isalpha()}
    palette=[list(map(int,','.join(r).replace('.',',').split(',')[:3])) for r in records('data/carcols.dat',('col',))]
    colors={r[0]:[int(i) for i in r[1:] if i.isdigit()] for r in records('data/carcols.dat',('car','car4'))}
    with (out/'cars.bin').open('wb') as fp,(out/'damage.bin').open('wb') as dmg:
        count=damaged=0
        sizes=[None]*212
        table=np.zeros((212,16),'<u4')
        dmg.write(bytes(14336))
        for r in records('data/vehicles.ide',('cars',)):
            # Emperor, Wayfarer and Dodo use tabs instead of the second comma.
            if len(r[1].split())==2:r[1:2]=r[1].split()
            assert r[4] in handling,r
            k=int(r[0]);cfg=handling[r[4]]
            if k>611 or k<400:continue
            combos=colors.get(r[1],[]) or [0,1]
            pair=combos[:2]
            paints=bytes(c for i in range(8) for c in palette[combos[i%len(combos)]%len(palette)])
            anchors={n:local[:3,3] for local,_,n,_ in frames(world[r[1]+'.dff'])}
            lights=np.array([anchors.get('headlights',[.7,2,0]),anchors.get('taillights',[.7,-2,0])],float)
            pieces=list(car(r[1],*(palette[c%len(palette)] for c in pair),dictionary=r[2]))
            if not pieces:continue
            body=shell(pieces,0,lights,paints)
            hull=np.concatenate([v for (v,t,c),_,broken in pieces if not broken])
            sizes[k-400]=[min(255,max(1,round(a*10))) for a in np.ptp(hull[:,:2],axis=0)]
            if not body:continue
            zones=0
            for _,zone,broken in pieces:
                if broken:zones|=zone
            if zones and any(broken for _,_,broken in pieces):
                damaged+=1
                mesh=shell(pieces,1,lights,paints)
                table[k-400,1:]=dmg.tell()
                dmg.write(mesh+bytes(80))
            fp.seek((k-400)*12288)
            top=float(cfg[12])/180
            while top>0:
                top-=.01
                if top*top*float(cfg[3])/2000<=float(cfg[13])/15000:break
            fp.write(struct.pack('<HHffff12s',k,{'bike':1,'bmx':2,'heli':3,'plane':4,'boat':5,'train':6,'trailer':7}.get(r[3],0),
                                  max(3,top*60),*map(float,(cfg[13],cfg[17],cfg[20])),r[1].upper().encode()))
            fp.write(struct.pack('<11fBBH',*(float(cfg[i]) for i in (1,2,3,8,9,10,14,18,21,22,29)),
                                 int(cfg[11]),ord(cfg[15]),int(cfg[32],16)&65535))
            fp.write(body);count+=1
        dmg.seek(0);dmg.write(table.tobytes())
        print(count,'vehicles,',damaged,'with native damage models,',len(np.unique(table))-1,'variants')
        assert count==212
        (root/'hulls.inc').write_text('// DFF width and length, decimetres; indexed by model - 400.\n'+
            '\n'.join('    '+''.join('{%d,%d},'%tuple(v) for v in sizes[i:i+10]) for i in range(0,212,10))+'\n','utf8')
