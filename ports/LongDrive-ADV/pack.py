"""Build a seekable 3D resource library. All coordinates in the renderer are metres."""
from convert import *
import json

def reduced(v,f,budget):
    if len(f)<=budget:return v,f
    # Weld UV seams before decimation. Preserve disconnected components.
    points,inv=np.unique(v,axis=0,return_inverse=True)
    if len(points)<4:return v[f[:1].flatten()],np.array([[0,1,2]])
    faces=inv.reshape(-1)[f]
    pts,idx=simplify.simplify(points.astype('d'),faces.astype('i'),target_count=budget,agg=7)
    if len(idx)==0 or len(idx)>max(6,budget*1.2):
        # Collapse nearby vertices together. Never punch holes by deleting
        # isolated triangles from the middle of a connected surface.
        span=np.ptp(points,axis=0).max()
        for step in np.geomspace(.002,1,25):
            cells=np.rint((points-points.min(0))/(span*step))
            _,ids,remap=np.unique(cells,axis=0,return_index=True,return_inverse=True)
            tri=remap.reshape(-1)[faces]
            tri=tri[(tri[:,0]!=tri[:,1])&(tri[:,1]!=tri[:,2])&(tri[:,0]!=tri[:,2])]
            if not len(tri):continue
            tri=tri[np.unique(np.sort(tri),axis=0,return_index=True)[1]]
            if not len(idx) or len(tri)<len(idx):pts,idx=points[ids],tri
            if len(idx)<=budget:break
        if not len(idx):pts,idx=points,faces[:1]
    pts=np.clip(pts,points.min(0),points.max(0))
    used,mapping=np.unique(idx,return_inverse=True)
    return pts[used],mapping.reshape(-1,3)

def geom(parts,budget,fit=True):
    vs=[];fs=[];colors=[];offset=0
    weights=np.array([len(f)**.8 for v,f,*_ in parts])
    for (v,f,c,*rest),weight in zip(parts,weights/weights.sum()):
        old,faces=v,f
        v,f=reduced(v,f,max(2,round(budget*weight)))
        if c.ndim==2 and f is not faces:c=c[cKDTree(old[faces].mean(1)).query(v[f].mean(1))[1]]
        fs.append(f+offset);vs.append(v);offset+=len(v)
        colors.append(np.broadcast_to(c,(len(f),3)))
    v=np.concatenate(vs);f=np.concatenate(fs)
    if fit:v=(v-(v.max(0)+v.min(0))/2)/max(1e-10,np.ptp(v,axis=0).max())
    return v,f,np.concatenate(colors)

def assembled(parts,budget):
    """Reduce a whole assembly, so chrome and screws cannot starve the body."""
    src=np.concatenate([v[f]for v,f,*_ in parts])
    colors=np.concatenate([np.broadcast_to(c,(len(f),3))for v,f,c,*_ in parts])
    xyz=src.reshape(-1,3)
    scale=np.ptp(xyz,axis=0).max()
    for cell in [0,.0015,.004,.008,.014,.022,.035,.06]:
        vox=(xyz/(cell*scale)).round() if cell and scale else xyz
        _,idx,a=np.unique(vox,axis=0,return_index=True,return_inverse=True)
        p=xyz[idx];f=a.reshape(-1,3)
        f=f[(f[:,0]!=f[:,1])&(f[:,1]!=f[:,2])&(f[:,0]!=f[:,2])]
        f=f[np.unique(np.sort(f),axis=0,return_index=True)[1]]
        if not len(f):return geom(parts,600,False)
        if len(f)>budget:p,f=simplify.simplify(p.astype('d'),f.astype('i'),target_count=budget)
        if len(f) and len(p)<=2100 and 4+len(p)*6+len(f)*8<=28000:
            p=np.clip(p,xyz.min(0),xyz.max(0))
            break
    if len(p)>2100 or not len(f) or 4+len(p)*6+len(f)*8>28000:return geom(parts,600,False)
    col=colors[cKDTree(src.mean(1)).query(p[f].mean(1))[1]]
    return p,f,col

def encode(v,f,col):
    assert np.abs(v).max()<64 and len(v)<65536 and len(f)<65536
    a,b,c=v[f].transpose(1,0,2)
    normals=np.cross(c-a,b-a)
    normals/=np.maximum(np.linalg.norm(normals,axis=1,keepdims=True),1e-12)
    l=normals@np.array([-.56,.78,.28])
    cols=(np.clip(col*(.81+.35*l[:,None]+.14*np.abs(normals[:,1:2])),0,255)).astype('u2')
    rgb=(cols[:,0]>>3)<<11|(cols[:,1]>>2)<<5|(cols[:,2]>>3)
    return struct.pack('<HH',len(v),len(f))+np.rint(v*512).astype('<i2').tobytes()+np.column_stack([f,rgb]).astype('<u2').tobytes()

class Bank:
    def __init__(self,name):
        self.name=name
        self.file=(sd/(name+'.bin')).open('wb')
        self.file.write(bytes(512));self.rows=[];self.names=[]
    def append(self,name,b,frames=1,ms=0):
        title=re.sub('[^A-Z0-9 ._/-]',' ',name.upper()).strip()[:36].encode()
        self.rows.append(struct.pack('<IIHH36s',self.file.tell(),len(b),frames,ms,title))
        self.names.append(name);self.file.write(b)
    def done(self):
        pos=self.file.tell()
        self.file.write(b''.join(self.rows));self.file.seek(0)
        self.file.write(struct.pack('<4sII',b'TLD2',len(self.rows),pos));self.file.close()
        (tmp/(self.name+'.json')).write_text(json.dumps(self.names,ensure_ascii=False),'utf8')
        print(self.name,len(self.rows),pos)

def texture(bank,name,im):
    im=im.convert('RGBA')
    im.thumbnail((232,106),Image.Resampling.LANCZOS)
    rgba=np.asarray(im)
    rgb=np.where(rgba[:,:,3]<64,0,np.maximum(1,pixels(rgba))).astype('>u2')
    bank.append(name,struct.pack('<HH',*im.size)+rgb.tobytes())

def pictures():
    bank=Bank('textures')
    for k in find(r'\.ctex$'):
        texture(bank,k.split('/')[-1].split('-')[0],decode(get(k)))
    for k in find(r'\.png$'):texture(bank,k,Image.open(io.BytesIO(get(k))))
    for k in find(r'\.(res|scn)$'):
        r=Reader(plain(get(k)));r.load()
        for i,x in enumerate(r.refs):
            if x['type']!='Image':continue
            d=x['data'];w,h=d['width'],d['height'];data=d['data']
            if d['format']=='RGB8':im=Image.frombytes('RGB',(w,h),data[:3*w*h])
            else:
                fun={'DXT5 RGBA8':tex.decode_bc3,'DXT1 RGB8':tex.decode_bc1,
                     'BPTC_RGBA':tex.decode_bc7,'ETC2_RGBA8':tex.decode_etc2a8}[d['format']]
                im=Image.frombytes('RGBA',(w,h),fun(data,w,h),'raw','BGRA')
            texture(bank,k.split('/')[-1].split('-')[0]+' '+str(i),im)
    bank.done()

def primitive(x):
    typ=x['type']
    if typ=='BoxMesh':
        v=np.array([[a,b,c]for a in [-1,1]for b in [-1,1]for c in [-1,1]])*np.array(x.get('size',[1,1,1]))/2
        from scipy.spatial import ConvexHull
        return v,ConvexHull(v).simplices
    if typ in ('QuadMesh','PlaneMesh'):
        a,b=x.get('size',[1,1])
        return np.array([[-a,-b,0],[a,-b,0],[a,b,0],[-a,b,0]])/2,np.array([[0,1,2],[0,2,3]])
    h=x.get('height',1.);rad=x.get('radius',.5)
    if typ=='CylinderMesh':rings=[(-h/2,0),(-h/2,x.get('bottom_radius',.5)),(h/2,x.get('top_radius',.5)),(h/2,0)]
    else:rings=[(h*.5*math.sin(a),rad*math.cos(a)) for a in np.linspace(-np.pi/2,np.pi/2,11)]
    v=[[math.sin(a)*r,y,math.cos(a)*r]for y,r in rings for a in np.arange(16)*np.pi/8]
    f=[]
    for j in range(len(rings)-1):
        for i in range(16):
            a=j*16+i;b=j*16+(i+1)%16;f.extend([(a,b,b+16),(a,b+16,a+16)])
    return np.array(v),np.array(f)

def meshes():
    bank=Bank('meshes');stats=collections.Counter()
    for k in find(r'\.(res|scn|mesh)$'):
        r=Reader(plain(get(k)));r.load()
        for i,x in enumerate(r.refs):
            if not x['type'].endswith('Mesh'):continue
            stats[x['type']]+=1
            name=x.get('resource_name') or k.split('/')[-1].split('-')[0]+' '+str(i)
            parts=[]
            if x['type']=='ArrayMesh':
                for s in x['_surfaces']:
                    v,f=meshdata(s);m=s.get('material')
                    col=np.array([192,173,149])
                    if isinstance(m,dict) and 'albedo_color'in m:col=np.array(m['albedo_color'][:3])*218
                    parts.append((v,f,col))
            else:parts=[(*primitive(x),np.array([185,164,147]))]
            v,f,c=geom(parts,580)
            # Use the available int16 precision for individual normalized
            # meshes. Give sub-pixel wire and rope a visible LCD silhouette.
            span=np.ptp(v,axis=0)
            if np.sort(span)[1]<.011:
                v=v*np.where(span<.011,.011/max(np.sort(span)[1],1e-8),1.)
            blob=encode(v*120,f,c)
            assert len(blob)<20000
            bank.append(name,blob)
    bank.done();print(stats)

if __name__=='__main__':globals()[sys.argv[1]]()
