"""Use the two baked Unity navigation surfaces, preserving different floors at the same XZ."""
from scene import *
from collections import defaultdict
from scipy.spatial import cKDTree
from scipy.sparse.csgraph import connected_components
def surface(k):
    q=lib.objects[k].read()
    for b in q.m_NavMeshTiles:
        d=bytes(b.m_MeshData);n,nv=struct.unpack_from('<ii',d,20)
        v=np.frombuffer(d,'<f4',nv*3,72).reshape(-1,3)
        v=Rotation.from_quat(quat(q.m_Rotation)).apply(v)+xyz(q.m_Position)
        rec=np.frombuffer(d,'<u2',n*16,72+nv*12).reshape(n,16)
        for r in rec:
            count=int(r[14])&255
            assert 3<=count<=6
            yield v[r[:count]]
def build():
    poly=list(surface(1972))+list(surface(1971))
    centers=np.array([v.mean(0) for v in poly])
    n=len(poly);adj=np.zeros((n,n),'i1');edge=defaultdict(list)
    for j,v in enumerate(poly):
        for p,q in zip(v,np.roll(v,1,axis=0)):
            edge[tuple(sorted([tuple(np.rint(p*100)),tuple(np.rint(q*100))]))].append(j)
    for row in edge.values():
        if len(row)==2:
            a,b=row;adj[a,b]=adj[b,a]=1
    c,labels=connected_components(adj,directed=False)
    print(n,centers.min(0),centers.max(0),c,Counter(labels.tolist()).most_common(20))
    for j in np.argsort(np.bincount(labels))[::-1][:16]:
        sel=centers[labels==j];print(j,len(sel),sel.min(0).round(1),sel.max(0).round(1))
    print('places',[(i,int(labels[np.linalg.norm(centers-pos(i),axis=1).argmin()])) for i in [873,609,2082,1646]])
    return poly,centers,adj
def export():
    poly,c,adj=build()
    _,labels=connected_components(adj,directed=False)
    # Keep narrow navigation islands and use explicit passages for discontinuities.
    links=[]
    for k in set(labels)-{2}:
        ix=np.where(labels==k)[0];other=np.where(labels==2)[0]
        d=np.linalg.norm(c[ix,None]-c[other],axis=2)
        i,j=np.unravel_index(d.argmin(),d.shape)
        x,y=ix[i],other[j]
        if k==1:y=np.where(labels==0)[0][np.argmin(np.linalg.norm(c[labels==0]-c[x],axis=1))]
        print('passage',k,x,y,c[x].round(1),c[y].round(1))
        links.append((int(x),int(y)))
    def near(p,group=2):
        return int(np.argmin(np.linalg.norm(c-p,axis=1)+1000*(labels!=group)))
    ids=[near(pos(873)),near(pos(609)),near(pos(2082)),near(pos(1646),9)]
    ids+=[near(pos(i)) for i in [112,2038,1514,96,1490,1193,2076]]
    for j in ids[:4]:print('goal',j,c[j],poly[j].round(1).tolist())
    verts={}
    polys=bytearray()
    for i,v in enumerate(poly):
        idx=[verts.setdefault(tuple(np.rint(q*256).astype(int)),len(verts)) for q in v]
        neighbors=list(np.where(adj[i])[0])
        assert len(neighbors)<=6
        polys+=struct.pack('<12H',*idx,*([65535]*(6-len(idx))),*neighbors,*([65535]*(6-len(neighbors))))
    v=np.int16(list(verts))
    (dest/'nav.bin').write_bytes(v.tobytes()+polys)
    (root/'nav.inc').write_text(f'constexpr int NV={len(v)},NP={len(poly)};\nconstexpr int startIDs[]={{'+','.join(map(str,ids))+'};\nconstexpr int bridges[][2]={'+','.join('{%d,%d}'%p for p in links)+'};\n','utf8')
    with (work/'eyes.dat').open('wb') as out:
        for i,v in enumerate(poly):
            samples=np.vstack([c[i],v*.82+c[i]*.18])
            samples[:,1]+=2.95
            samples=np.vstack([samples,c[i]+[0,1.35,0]])
            out.write(struct.pack('<I',len(samples))+np.float32(samples).tobytes())
    np.savez(work/'nav.npz',centers=c,groups=labels,adj=adj)
if __name__=='__main__':export()
