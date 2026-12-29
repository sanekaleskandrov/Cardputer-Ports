"""Reproject the authored collision chains and scenery to the side-view camera."""
from scene import *
import re,json,zlib
from unity import data
import terrain

def paletted(im,n=255):
    p=im.convert('RGB').quantize(colors=n,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE)
    colors=np.array(p.getpalette(),dtype=np.uint16).reshape((-1,3))
    palette=np.zeros(256,dtype='<u2')
    palette[1:1+len(colors)]=(colors[:,0]>>3)*2048+(colors[:,1]>>2)*32+(colors[:,2]>>3)
    return p,palette.tobytes()

def atlas(items,colors=255):
    # Images share one local RGB565 palette. Index 0 is transparent.
    raw=bytearray();coords=[]
    for im in items:
        coords.append((len(raw)//4,*im.size))
        raw.extend(im.convert('RGBA').tobytes())
    pixels=len(raw)//4
    raw.extend(bytes(-pixels%128*4))
    im=Image.frombytes('RGBA',(128,len(raw)//512),bytes(raw))
    p,colors=paletted(im,colors)
    ind=np.where(np.asarray(im)[:,:,3]>80,np.asarray(p)+1,0).astype('u1')
    return colors+ind.tobytes()[:pixels],coords

def texture(k,name):
    return next(o.read().image.convert('RGBA') for o in art(k)[0].objects.values() if o.type.name=='Texture2D' and o.peek_name()==name)

def compress_road(y):
    # 256 Unity units per block and a 32-unit overlap on each side.
    raw=bytearray()
    for j in range(0,len(y),512):
        x=y[np.clip(np.arange(j-64,j+576),0,len(y)-1)].astype('<i2').tobytes()
        raw+=struct.pack('<I',zlib.crc32(x))+x
    return raw

def track(k):
    s=Scene('level%d'%k)
    finish=next(s.mat[j][0,3] for j,n in s.path.items() if n=='LineFinish')
    length=math.ceil(finish)
    lines=[[],[]];obstacles=[]
    for j,path in s.path.items():
        m=s.mat[j]
        x,y,z=m[:3,3]
        item=s.name[j]
        edge=s.part(j,'EdgeCollider2D')
        if edge and edge['m_Enabled'] and not edge['m_IsTrigger']:
            ox,oy=edge['m_Offset'].values()
            points=np.array([[p['x']+ox,p['y']+oy,0,1] for p in edge['m_Points']])@m.T
            lines[int(path.startswith('Meshes'))].append(points[:,:2])
        if path.startswith('Meshes') and -1<x<length+1:
            if re.match(r'(RoadLog|Log\d|Barrel|WoodCrate)',item):
                collider=s.part(j,'CircleCollider2D')
                if collider:
                    radius=collider['m_Radius']*np.linalg.norm(m[:2,0])
                    obstacles.append((x,y,radius,2 if 'Barrel' in item else 1))
                elif item.startswith('WoodCrate'):obstacles.append((x,y,.51,3))
    axis=np.arange(length*2+1)*.5
    def profile(chains):
        h=np.full_like(axis,np.nan)
        for chain in chains:
            for (x,y),(xx,yy) in zip(chain,chain[1:]):
                if abs(xx-x)<.00001:continue
                l=max(0,math.ceil(min(x,xx)*2));r=min(len(axis),math.floor(max(x,xx)*2)+1)
                if l>=r:continue
                h[l:r]=np.fmax(h[l:r],y+(axis[l:r]-x)*(yy-y)/(xx-x))
        return h
    h=profile(lines[0])
    mask=~np.isnan(h)
    assert np.count_nonzero(mask)>length, (k,np.count_nonzero(mask))
    h=np.interp(axis,axis[mask],h[mask])
    # Some decorative and under-bridge colliders run backwards under the course.
    extra=profile(lines[1])
    y=np.fmax(h,np.minimum(h+6,extra))
    for x,v,r,kind in obstacles:
        if r<.05 or r>3:continue
        l=max(0,int((x-r)*2));right=min(len(y),int((x+r)*2)+2)
        if right>l:
            dx=(axis[l:right]-x)/r
            hit=(v+(r if kind==3 else r*np.sqrt(np.maximum(0,1-dx**2))))
            y[l:right]=np.maximum(y[l:right],np.where(np.abs(dx)<=1,np.minimum(hit,h[l:right]+5),h[l:right]))
    def smooth(a):
        return np.convolve(np.pad(a,2,mode='edge'),[.08,.22,.4,.22,.08],'valid')
    a=np.stack([smooth(h),smooth(y)],axis=1)
    assert np.max(abs(a))<250
    road=compress_road(np.rint(a*128))
    mesh=terrain.bake(s,a[:,0],k)
    back=next(j for j,path in s.path.items() if path.endswith('/Background/0'))
    source,i,d=s.sprite(back)
    bg=art(terrain.srcID(source))[0].objects[i].peek_name()
    sky=texture(k,bg).resize((224,84),Image.Resampling.LANCZOS)
    raw,_=atlas([sky])
    meta=dict(level=k,finish=round(float(finish),2),edges=sum(map(len,lines)),points=sum(len(c) for chains in lines for c in chains),
              background=bg,obstacles=len(obstacles),**mesh,
              minY=round(float(h.min()),2),maxY=round(float(h.max()),2),slope=round(float(np.max(abs(np.diff(h))))*2,2))
    for name,b in (('road',road),('sky',raw)):(work/f'{name}{k}').write_bytes(b)
    return meta

if __name__=='__main__':
    result=[]
    for k in (15,7,8,9,10,11,12,13,14,16,17,18,19,20):
        result.append(track(k))
        print(result[-1],flush=True)
    (work/'tracks.json').write_text(json.dumps(result,indent=1))
