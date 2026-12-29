"""Compile IPL placements to 48 m streaming sectors. All coordinates in SA metres."""
from assets import *
from collections import Counter, defaultdict
from PIL import ImageDraw
from scipy.ndimage import distance_transform_edt

X,Y,N,M,S=1800,-2080,18,16,48
W,H=N*S,M*S
SIZE=20480
LIMIT=(SIZE-8-S*S)//18
blocks=defaultdict(list)
tiles={}
importance=Counter()
height=np.full((H,W),np.nan)
priority=np.zeros((H,W))
walls=Image.new('L',(W,H))
pen=ImageDraw.Draw(walls)
def color565(rgb):
    r,g,b=map(int,rgb)
    return (r>>3)<<11|(g>>2)<<5|(b>>3)
def material(d,name,rgb):
    key=d+':'+name if name else str(rgb)
    if key not in tiles:
        im=txd(d).get(name) if name else None
        if im is None:
            tiles[key]=None,color565(rgb if max(rgb)<250 else (155,147,138))
        else:
            a=np.array(im.resize((8,8),Image.Resampling.BOX))
            c=a[a[:,:,3]>90,:3]
            avg=c.mean(0) if len(c) else np.array([86,114,52])
            tiles[key]=np.where(a[:,:,3]<64,0,((a[:,:,0].astype(int)>>3)<<11)|
                     ((a[:,:,1].astype(int)>>2)<<5)|(a[:,:,2]>>3)|1).astype('<u2'),color565(avg)
    return key
def collect():
    count=0
    for iid,p in instances():
        if not (X-150<p[0]<X+W+150 and Y-150<p[1]<Y+H+150) or iid not in ide:continue
        name,d=ide[iid]
        if name.startswith('lod') or 'lod' in d or name.endswith('_lod'):continue
        obj=world.get(name+'.dff')
        if not obj:continue
        road=any(w in name for w in ('road','street','freew','hiway','rd_', 'rdla','pavem')) and 'sign' not in name
        land=road or any(w in name for w in ('land','ground','grass','grnd','park','drain','glen','beach','pave'))
        tree=any(w in name for w in ('bush','tree','veg','palm','plant','bch_'))
        if 'alpha' in name and not tree:continue
        for g in geometries(obj):
            v,idx,uv,mi,mats,_=geometry(g)
            if not len(v) or not len(idx):continue
            pos=v@rot(p[3:])+p[:3]-[X,Y,0]
            if pos[:,0].max()<0 or pos[:,1].max()<0 or pos[:,0].min()>=W or pos[:,1].min()>=H:continue
            count+=1
            names=[material(d,k,c) for k,c in mats]
            verts=pos[idx]
            normal=np.cross(verts[:,1]-verts[:,0],verts[:,2]-verts[:,0])
            areas=np.linalg.norm(normal,axis=1)
            for f in np.flatnonzero(areas>(.015 if land else .08)):
                a=verts[f]
                area=areas[f]
                nz=normal[f,2]/area
                cx,cy,cz=a.mean(0)
                if not (-48<=cx<W+48 and -48<=cy<H+48 and -9<cz<90):continue
                if not tree and nz>.50 and -6<cz<55 and area>.15:
                    floor(a,normal[f,2],3 if road else 2 if land else 1)
                if not tree and abs(nz)<.18 and area>1.2 and np.ptp(a[:,2])>.8:
                    lo,hi=a[:,2].min(),a[:,2].max()
                    if lo<18 and hi>12.95 and not road:
                        pen.line([tuple(pt) for pt in a[:,:2]],fill=1)
                if nz<-.65 and not tree and not land:continue
                mat=names[mi[f]]
                lighting=1 if tree else .73+.27*abs(nz)+.12*normal[f,0]/area
                importance[mat]+=min(area,45)/(1+((cx-696)**2+(cy-408)**2)/2500)
                split(a,uv[idx[f]],area,mat,lighting,2.2 if land else .65 if tree else 1)
    print('Placements:',count,'tiles:',len(tiles),'cells:',len(blocks))

def floor(a,det,level):
    x0,y0=np.maximum(0,np.floor(a[:,:2].min(0)).astype(int))
    x1,y1=np.minimum([W,H],np.ceil(a[:,:2].max(0)).astype(int))
    if x0>=x1 or y0>=y1:return
    (x,y,z),(b,c,e),(f,g,h)=a
    xx=np.arange(x0,x1)[None,:]+.5-x
    yy=np.arange(y0,y1)[:,None]+.5-y
    u=(xx*(g-y)-yy*(f-x))/det
    v=(yy*(b-x)-xx*(c-y))/det
    zz=z+u*(e-z)+v*(h-z)
    r=priority[y0:y1,x0:x1]
    score=level-.004*np.abs(zz-12.5)
    take=(u>=0)&(v>=0)&(u+v<=1)&(score>r)
    height[y0:y1,x0:x1][take]=zz[take]
    r[take]=score[take]

def split(a,uv,area,key,light,weight):
    c=a[:,:2].mean(0)
    center=(c//S+.5)*S
    if np.max(abs(a[:,:2]-center))>31.5:
        k=int(np.argmax(((a[[1,2,0],:2]-a[:,:2])**2).sum(1)))
        if area<.001:return
        i,j=(k+1)%3,(k+2)%3
        for t in (k,i):
            xyz=a.copy();tex=uv.copy()
            xyz[t]=(a[k]+a[i])*.5;tex[t]=(uv[k]+uv[i])*.5
            split(xyz,tex,area/2,key,light,weight)
        return
    x,y=map(int,center//S)
    if not (0<=x<N and 0<=y<M):return
    # One texel per eighth of a UV unit. Rebase by whole repeats before packing.
    q=np.empty((3,5),np.int8)
    q[:,:2]=np.rint((a[:,:2]-center)*4)
    q[:,2]=np.clip(np.rint(a[:,2]*4)-96,-128,127)
    q[:,3:]=np.clip(np.rint((uv-np.round(uv.mean(0)))*8),-128,127)
    blocks[x,y].append((area*weight,q.tobytes(),key,light))

def write():
    # Fill tiny seams; keep large holes inaccessible.
    dist,near=distance_transform_edt(np.isnan(height),return_indices=True)
    field=height[tuple(near)]
    h=np.clip(np.rint((field+8)*4),1,255).astype('u1')
    h[(dist>4)|((np.array(walls)>0)&(priority<2.8))]=0
    common=[k for k,_ in importance.most_common() if tiles[k][0] is not None][:255]
    indexes={k:i+1 for i,k in enumerate(common)}
    with (out/'city.bin').open('wb') as fp:
        fp.write(struct.pack('<4s6i',b'SA01',X,Y,N,M,S,SIZE).ljust(512,b'\0'))
        fp.write((bytes(128)+b''.join(tiles[k][0].tobytes() for k in common)).ljust(32768,b'\0'))
        for j in range(M):
            for i in range(N):
                group=sorted(blocks[i,j],key=lambda t:-t[0])[:LIMIT]
                data=bytearray(struct.pack('<II',j*N+i,len(group)))
                data.extend(h[j*S:j*S+S,i*S:i*S+S].tobytes())
                for _,xyz,k,l in group:
                    tex=indexes.get(k,0)
                    data.extend(xyz)
                    data.extend(struct.pack('<BH',tex,round(l*256) if tex else tiles[k][1]))
                fp.write(data.ljust(SIZE,b'\0'))
    print('triangles',sum(min(len(g),LIMIT) for g in blocks.values()),'spawn',h[410,695], 'meters',h[410,695]/4-8)
    # Compact overview shared by full map and radar.
    c=np.zeros((H,W),np.uint8)
    c[h>0]=1;c[priority>2.8]=2;c[h==0]=0
    (out/'radar.bin').write_bytes(Image.fromarray(c).resize((216,192),Image.Resampling.NEAREST).tobytes())
    Image.fromarray(np.where(h==0,0,np.where(priority>2.8,245,114)).astype('u1')[::-1]).save(root/'streets.png')
if __name__=='__main__':
    collect()
    write()
