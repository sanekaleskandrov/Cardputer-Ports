"""Build spatially grouped indexed triangle lists from the APK's level and car meshes."""
from convert import *
import fast_simplification
from scipy.spatial import cKDTree

atlas=np.asarray(image('gfx/level.jpg'),dtype='f')
leaves=np.asarray(image('gfx/sprites.png'),dtype='f')
def normals(t):
    a=np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0])
    area=np.linalg.norm(a,axis=1)
    return a/np.maximum(area[:,None],1.e-7),area

def simplify(tris,colors,target,weight):
    # Weld Blender's split normals before decimation. Match simplified faces
    # by position AND normal so that roofs don't borrow the facade material.
    points,indices=np.unique(tris.reshape(-1,3),axis=0,return_inverse=True)
    if len(tris)<=target:return tris,colors
    v,f=fast_simplification.simplify(points.astype('d'),indices.reshape(-1,3).astype('i'),
                                    target_count=target,agg=8)
    small=v[f]
    def descriptors(t):return np.c_[t.mean(1),normals(t)[0]*weight]
    nearest=cKDTree(descriptors(tris)).query(descriptors(small))[1]
    return small,colors[nearest]

def district(name):
    raw=zlib.decompress(data('levels/'+name+'.mesh'))
    at=0;points=[];paints=[]
    for batch in range(10):
        nv=struct.unpack_from('<I',raw,at)[0]
        v=np.frombuffer(raw,'<f4',12*nv,at+4).reshape(-1,12)
        at+=4+48*nv
        nf=struct.unpack_from('<I',raw,at)[0]
        f=np.frombuffer(raw,'<u2',3*nf,at+4).reshape(-1,3)
        at+=4+6*nf
        if not nf or batch not in [0,1,2,6]:continue
        q=v[f];p=q[:,:,:3]
        vis=(p[:,:,1].max(1)>.55)&(abs(p[:,:,0].mean(1)-92)<149)&(abs(p[:,:,2].mean(1))<70)
        vis&=normals(p)[1]>.032
        q=q[vis];p=p[vis]
        if not len(q):continue
        mid=q.mean(1)
        tex=leaves if batch in [1,6] else atlas
        n=len(tex)
        uv=np.clip((mid[:,6:8]*n).astype(int),0,n-1)
        col=tex[uv[:,1],uv[:,0]]
        if n==512:
            mask=col[:,3]>82
            p=p[mask];col=col[mask];mid=mid[mask]
        if not len(p):continue
        shade=.61+.64*np.maximum(0,mid[:,3:6]@[.67,.68,-.3])
        tint=col[:,:3]*mid[:,8:11]*[1.09,1.04,.98]*np.minimum(1.05,mid[:,11:]*1.3)*shade[:,None]
        if batch==2:tint[:]=[79,107,119]
        if name=='citynight':
            tint*=[.53,.61,.85]
            if batch==2:tint[::3]=[250,200,107]
        points.append(p);paints.append(tint)
    return np.vstack(points),np.vstack(paints)

def motor(car):
    b=data('cars/'+car.get('type')+'.ply')
    nv=int(re.search(rb'element vertex (\d+)',b)[1])
    lines=b.split(b'end_header')[1].strip().splitlines()
    v=np.array([list(map(float,x.split())) for x in lines[:nv]])
    faces=[]
    for row in lines[nv:]:
        f=list(map(int,row.split()))[1:]
        for i in range(2,len(f)):faces.append((f[0],f[i-1],f[i]))
    f=np.array(faces);paint=np.fromstring(car.get('color','1 1 1'),sep=' ')
    color=v[:,6:9]
    # Give the blue-grey glass enough contrast against pale bodywork on RGB565.
    glass=(abs(color-[161,187,192])<7).all(1)
    color[glass]=[48,79,95]
    color[color.min(1)>249]=paint*235+19
    light=np.clip(v[:,3:6]@[.27,.35,.13]+.74,.44,1.1)
    return simplify(v[f,:3],(color*light[:,None])[f].mean(1),158,.27)

def town_lod(t,c,target):
    if len(t)<=target:return t,c
    # Open gables and bridge decks must keep their original silhouettes.
    # Reserve the strongest projected faces, simplify only the detail pass.
    norm,area=normals(t)
    score=area*(.09+abs(norm[:,1])+.28*np.maximum(0,norm[:,2]))
    keep=np.argsort(-score)[:int(target*.48)]
    rest=np.ones(len(t),bool);rest[keep]=False
    a,b=simplify(t[rest],c[rest],target-len(keep),1.1)
    return np.vstack([t[keep],a]),np.vstack([c[keep],b])

def commands(t,c,car=False):
    # Each packet is self-contained, <= 160 vertices, 255 triangles.
    # Bounding boxes allow frustum culling before touching vertex data.
    if not len(t):return b''
    if car:
        coords=np.clip(np.rint(t*21),-127,127).astype('i1')
    else:
        coords=np.rint((t+[64,5,80])*[12,10,12]).astype('i4')
        coords=np.clip(coords,0,[4095,511,2047])
    raw=[]
    def split(ids):
        nonlocal raw
        a=coords[ids];center=t[ids].mean(1)
        v,index=np.unique(a.reshape(-1,3),axis=0,return_inverse=True)
        if len(ids)>255 or len(v)>160 or (not car and len(ids)>24 and np.ptp(center[:,[0,2]],axis=0).max()>28):
            axis=np.ptp(center,axis=0).argmax()
            seq=ids[center[:,axis].argsort()]
            split(seq[:len(seq)//2]);split(seq[len(seq)//2:]);return
        if car:
            buf=v.tobytes()
        else:
            buf=(v[:,0]+(v[:,1]<<12)+(v[:,2]<<21)).astype('<u4').tobytes()
        minx,_,minz=t[ids].min((0,1));maxx,maxy,maxz=t[ids].max((0,1))
        info=struct.pack('<BBhhhhH',len(v),len(ids),int(minx)-1,int(maxx)+1,int(minz)-1,int(maxz)+1,max(0,int(maxy)+1))
        raw.append(info+buf+np.c_[index.reshape(-1,3),c[ids]].astype('u1').tobytes())
    split(np.arange(len(t)))
    return b''.join(raw)+bytes(12)

def palette(colors):
    im=Image.fromarray(np.clip(colors,0,255).astype('u1').reshape(-1,1,3)).quantize(256,dither=Image.Dither.NONE)
    lut=rgb565(np.asarray(im.getpalette(),dtype='u1').reshape(1,-1,3)).ljust(512,b'\0')
    return lut,np.asarray(im).ravel()

def pack3d():
    with (out/'MESH.BIN').open('wb') as bank:
        bank.write(bytes(512));starts=[]
        for i,n in enumerate(levels):
            starts.append(bank.tell())
            m=np.load(work/(n+'.npz'))
            floor=m['ground'].astype('f')
            if i==4:floor*=[.56,.60,.8]
            fp,ground=palette(cv2.convertScaleAbs(floor,alpha=1.09,beta=-6).reshape(-1,3))
            bank.write(fp+ground.tobytes())
            # Share the high five bits of the collision grid with road height.
            # A median rejects tiny fences and traffic signs alongside ramps.
            road=surface(i,m['h'],m['mat'])
            heights=cv2.medianBlur(np.clip(m['h']*2.5+.5,0,31).astype('u1'),3)
            heights[(road==2)|(road==3)]=0
            bank.write(heights.tobytes())
            t,c=district(n);fleet=[motor(a) for a in parse(n)[0]]
            target=9500
            while True:
                meshes=[town_lod(t,c,target)]+fleet
                lut,idx=palette(np.vstack([color for _,color in meshes]))
                at=0;offsets=[];stream=b''
                for j,(tri,col) in enumerate(meshes):
                    offsets.append(len(stream))
                    stream+=commands(tri,idx[at:at+len(tri)],j>0)
                    at+=len(tri)
                if len(stream)<=85000:break
                target=int(target*.87)
                assert target>1000
            offsets.append(len(stream))
            bank.write(lut+struct.pack('<20I',*offsets,*([0]*(20-len(offsets))))+stream)
            bank.write(bytes(-bank.tell()%512))
            print(n,len(meshes[0][0]),'triangles,',len(stream),'bytes',flush=True)
        bank.seek(0);bank.write(b'DNC3D002'+struct.pack('<8I',*starts))
if __name__=='__main__':pack3d()
