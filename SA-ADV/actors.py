"""Bake SA's ANP3 skeleton tracks to pose banks and assemble vehicle atomics."""
from assets import *
from scipy.spatial import cKDTree
import fast_simplification as simplify

def clips():
    d=read('anim/ped.ifp')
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
    rgb=sample(im,uv[f[src]].mean(1))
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

def car():
    b=world['greenwoo.dff']
    gs=geometries(b)
    mats=[];names=[]
    for local,parent,name,_ in frames(b):
        mats.append(mats[parent]@local if parent>=0 else local)
        names.append(name)
    for _,a in chunks(sub(b,16),20):
        frame,index=struct.unpack_from('<ii',sub(a,1))
        name=names[frame]
        if '_dam' in name or '_vlo' in name:continue
        p,f,uv,mi,m,_=geometry(gs[index])
        if not len(f):continue
        v,tri,src=reduce(p,f,44 if name=='wheel' else 410 if name=='chassis' else 80)
        rgb=[]
        for tex,color in m:
            if color in ([60,255,0],[255,0,175]):color=[28,143,89]
            elif 'shatter' in tex or 'glass' in tex:color=[39,62,75]
            elif 'light' in tex:color=[235,57,38]
            elif 'tyre' in tex:color=[26,28,30]
            elif max(color)>200:color=[110,118,123] if 'interior' not in tex else [54,45,43]
            rgb.append(color)
        for i in ([i for i,n in enumerate(names) if n.startswith('wheel_')] if name=='wheel' else [frame]):
            mat=mats[i]
            yield v@mat[:3,:3].T+mat[:3,3],tri,np.array(rgb)[mi[src]]

def encode(pieces,size,report=False):
    vs=[];ts=[];cs=[];count=0
    for p,t,c in pieces:
        vs.append(p);ts.append(t+count);count+=len(p);cs.append(c)
    v=np.concatenate(vs);f=np.concatenate(ts);rgb=np.concatenate(cs)
    v[:,2]-=v[:,2].min()
    a,b,c=v[f].transpose(1,0,2)
    normal=np.cross(b-a,c-a)
    light=.72+.40*abs(normal@[.42,.27,.87])/np.maximum(.00001,np.linalg.norm(normal,axis=1))
    r,g,b=np.clip(rgb*light[:,None],0,255).astype(int).T
    colors=((r>>3)<<11)|((g>>2)<<5)|(b>>3)
    data=struct.pack('<HH',len(v),len(f))+np.rint(v*2048).astype('<i2').tobytes()+np.column_stack([f,colors]).astype('<u2').tobytes()
    if report:print('vertices/faces',len(v),len(f),'bounds',v.min(0).round(2),v.max(0).round(2),'bytes',len(data))
    assert np.isfinite(v).all() and len(v)<=1200 and len(data)<=size and f.max()<len(v)
    return data.ljust(size,b'\0')

if __name__=='__main__':
    player=img('player')
    parts=[('head','player_face',108),('hands','hands',52),('vest','vest',172),
           ('jeans','jeansdenim',158),('sneaker','sneakerbincblk',76)]
    cj=[skin(player[model+'.dff'],next(textures(player[tex+'.txd']))[1],limit) for model,tex,limit in parts]
    anim=dict(clips())
    with (out/'actors.bin').open('wb') as fp:
        fp.write(encode(car(),20480,True))
        for name,n in [('idle_stance',4),('walk_player',12),('run_player',12)]:
            for i in range(n):
                fp.write(encode((p(anim[name],i/n) for p in cj),8192,i==0))
        for model in ['fam1','fam2','fam3']:
            actor=skin(world[model+'.dff'],next(iter(txd(model).values())),300)
            for i in range(8):
                fp.write(encode([actor(anim['walk_civi'],i/8)],4096,i==0))
