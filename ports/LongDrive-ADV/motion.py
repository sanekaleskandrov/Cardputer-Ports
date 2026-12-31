"""Sample the original Godot transform tracks and skin the handheld LOD offline."""
from pack import *
from scipy.spatial.transform import Rotation

def tracks(clip):
    out={}
    for k,v in clip.items():
        if not k.endswith('/type'):continue
        prefix=k[:-4];kind=v.split('_')[0]
        a=clip[prefix+'keys'].reshape(-1,6 if kind=='rotation' else 5)
        out[clip[prefix+'path'],kind]=a
    return out

def sample(keys,t):
    values={}
    for k,a in keys.items():
        j=np.searchsorted(a[:,0],t)
        if j==0 or j==len(a):values[k]=a[0 if not j else -1,2:];continue
        x,y=a[j-1:j+1];u=(t-x[0])/(y[0]-x[0])
        a0=x[2:];a1=y[2:]
        if len(a0)==4 and a0@a1<0:a1=-a1
        values[k]=a0+(a1-a0)*u
    return values

def pose(path,m,values):
    p=values.get((path,'position'));r=values.get((path,'rotation'));s=values.get((path,'scale'))
    if p is not None:m[:3,3]=p
    if r is not None or s is not None:
        sc=np.linalg.norm(m[:3,:3],axis=0)
        rot=Rotation.from_quat(r).as_matrix() if r is not None else m[:3,:3]/np.maximum(1e-12,sc)
        m[:3,:3]=rot*(s if s is not None else sc)
    return m

def setup(k,nodes):
    parts=[]
    for i,(p,n,o,v)in enumerate(nodes):
        if 'mesh' not in v:continue
        if 'car08.'in k and p!=107:continue
        color=[180,157,122]
        if 'rabbi.'in k:color=[187,159,136] if n=='Icosphere' else [255,32,14]
        if 'bat2.'in k:color=[113,94,105]
        for s in v['mesh']['_surfaces']:
            pts,f=meshdata(s)
            a,b=reduced(pts,f,190 if len(nodes)<50 else 21 if 'csonti'in k else 73)
            skin=None
            if 'skin'in v:
                w=np.frombuffer(s['skin_data'],'<u2').reshape(len(pts),2,-1)[cKDTree(pts).query(a)[1]]
                sk=v['skin']
                binds=[(sk[f'bind/{j}/name'],matrix(sk[f'bind/{j}/pose']))for j in range(sk['bind_count'])]
                skin=binds,w[:,0],w[:,1]/65535.
            parts.append((i,p,a,b,skin,color))
    return parts

def frame(nodes,parts,values):
    world=[];paths=[];bones={}
    for i,(p,n,o,v)in enumerate(nodes):
        path=('/'.join(filter(None,[paths[p],n]))if p>=0 else '')
        paths.append(path)
        m=pose(path,matrix(v.get('transform')),values)
        world.append(world[p]@m if p>=0 else m)
        if 'bones/0/name'in v:
            local=[];j=0
            while f'bones/{j}/name'in v:
                key=f'bones/{j}/';name=v[key+'name'];parent=v[key+'parent']
                m=pose(path+'/'+name,matrix(v[key+'rest']),values)
                local.append(local[parent]@m if parent>=0 else m)
                bones[i,name]=world[i]@local[-1];j+=1
    vs=[];fs=[];colors=[];offset=0
    for i,p,v,f,skin,c in parts:
        if skin:
            binds,idx,w=skin
            xf=np.array([bones[p,n]@m for n,m in binds])
            tr=np.einsum('ij,ijkl->ikl',w,xf[idx])
            pts=np.einsum('ijk,ik->ij',tr[:,:3,:3],v)+tr[:,:3,3]
        else:pts=v@world[i][:3,:3].T+world[i][:3,3]
        vs.append(pts);fs.append(f+offset);offset+=len(v)
        colors.append(np.broadcast_to(c,(len(f),3)))
    return np.concatenate(vs),np.concatenate(fs),np.concatenate(colors)

def bake():
    bank=Bank('motion')
    for k in find(r'\.scn$'):
        r=Reader(plain(get(k)));r.load()
        clips=[x for x in r.refs if x['type']=='Animation']
        if not clips:continue
        nodes=scene(k);parts=setup(k,nodes)
        for clip in clips:
            name=k.split('/')[-1].split('.')[0]+' '+clip['resource_name'].split('|')[-1]
            length=clip.get('length',1)
            count=max(1,round(length*12));keys=tracks(clip)
            frames=[frame(nodes,parts,sample(keys,i*length/count))for i in range(count)]
            points=np.concatenate([v for v,f,c in frames]);origin=(points.max(0)+points.min(0))/2
            extent=np.ptp(points,axis=0).max()
            blobs=[encode((v-origin)/extent,f,c)for v,f,c in frames]
            print(name,count,len(blobs[0]),len(set(blobs)),np.ptp(points,axis=0).round(2))
            assert len(blobs[0])<20000
            bank.append(name,b''.join(blobs),count,max(1,round(length*1000/count)))
    bank.done()

if __name__=='__main__':bake()
