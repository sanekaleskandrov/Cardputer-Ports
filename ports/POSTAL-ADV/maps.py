"""Bake hood sprite layers, terrain and per-difficulty realm records into SD tiles."""
import math,re
from scipy import ndimage
from PIL import ImageEnhance
from postal import *

def grid(data):
    assert data.startswith(b'_MultiGrid_\0')
    version,w,h,comp,mx,my,code,gw,gh,n=struct.unpack_from('<10h',data,12)
    assert (version,comp,mx,my,code)==(1,1,7,7,2)
    g=np.frombuffer(data,'<i2',gw*gh,48).reshape(gh,gw)
    tiles=np.zeros((n,8,8),np.int16)
    tiles[1:]=np.frombuffer(data,'<i2',offset=48+gw*gh*2).reshape(-1,8,8)
    out=tiles[(-g).clip(0)]
    out[g>=0]=g[g>=0,None,None]
    return out.transpose(0,2,1,3).reshape(gh*8,gw*8)[:h,:w].copy()

def sprites(b):
    assert b[:4]==b'SPRY'
    pos=10
    for i in range(struct.unpack_from('<H',b,8)[0]):
        assert b[pos:pos+4]==b'SPRT'
        x,y=struct.unpack_from('<2h',b,pos+8)
        w,h=struct.unpack_from('<2H',b,pos+130)
        p=pos+152
        assert b[p:p+10]==b'__FSPR8__\0',(pos,b[p:p+10])
        size,length=struct.unpack_from('<II',b,p+14)
        p+=38
        pixels=np.frombuffer(b,'u1',size,p)
        code=b[p+size:p+size+length]
        pos=p+size+length+8*(h+1)
        image=np.zeros((h,w),'u1')
        j=k=0
        for line in image:
            dx=0
            while code[k]!=255:
                dx+=code[k];n=code[k+1];k+=2
                line[dx:dx+n]=pixels[j:j+n]
                dx+=n;j+=n
            k+=1
        assert j==size and k==length
        yield x,y,image
    assert pos==len(b)

def compose(sak,key):
    base=sak.image(key+'.bmp')
    w,h=base.size
    rgb=np.array(base.convert('RGB'))
    pal=np.array(base.getpalette(),dtype=np.uint8).reshape(-1,3)
    cover=np.zeros((h,w),'u1')
    for i in range(16):
        name=key+f'{i//2:02}'+('a' if i%2 else 'o')+'.say'
        if name not in sak.table:continue
        for x,y,im in sprites(sak[name]):
            y1,x1=max(0,y),max(0,x)
            y2,x2=min(h,y+im.shape[0]),min(w,x+im.shape[1])
            if y2<=y1 or x2<=x1:continue
            block=im[y1-y:y2-y,x1-x:x2-x]
            use=block!=0
            color=pal[block[use]]
            target=rgb[y1:y2,x1:x2]
            if i%2:color=(target[use].astype('u2')*2+color.astype('u2')*3)//5
            target[use]=color
            cover[y1:y2,x1:x2][use]=min(15,i+1)
    image=Image.fromarray(rgb).resize((w//2,h//2),Image.Resampling.LANCZOS)
    image=ImageEnhance.Contrast(image).enhance(1.05)
    image=ImageEnhance.Brightness(image).enhance(1.12)
    cover=Image.fromarray(cover).resize(((w//2+1)//2,(h//2+1)//2),Image.Resampling.NEAREST)
    return image,cover

def tiles(image,cover):
    w,h=image.size
    nx,ny=(w+63)//64,(h+63)//64
    im=image.quantize(256,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE)
    palette=Image.frombytes('RGB',(256,1),bytes(im.getpalette()).ljust(768,b'\0'))
    raw=bytearray()
    for y in range(ny):
        for x in range(nx):
            raw+=im.crop((64*x,64*y,64*x+64,64*y+64)).tobytes()
            mask=np.asarray(cover.crop((32*x,32*y,32*x+32,32*y+32)))
            raw+=(mask[:,::2]|(mask[:,1::2]<<4)).tobytes()
    return rgb565(palette),raw

def largest_area(mask):
    labels,_=ndimage.label(mask)
    return labels==np.argmax(np.bincount(labels.ravel())[1:])+1

def walk_rows(free):
    # Each row holds sorted pairs of inclusive left / exclusive right edges.
    # The leading offsets are word indices, including the offset table itself.
    y,x=np.nonzero(np.diff(free,axis=1))
    counts=np.bincount(y,minlength=len(free))
    assert not np.any(counts%2)
    offsets=len(free)+1+np.r_[0,counts.cumsum()]
    assert offsets[-1]<65536
    return np.r_[offsets,x+1].astype('<u2').tobytes()

def terrain(sak,key,angle):
    mp=grid(sak[key+'.mp1'])
    layers=grid(sak[key+'.mp2'])
    h,w=mp.shape
    gh,gw=h//12,w//12
    assert gw*gh<=31000
    # MP1 heights are in four-unit increments. Detect steps over the 15-unit
    # limit BEFORE reducing resolution; otherwise an eight-pixel fence can
    # have a median height of zero on both sides of a cell boundary.
    mp=mp[:gh*12,:gw*12]
    height=mp&255
    edges=ndimage.maximum_filter(height,3)-ndimage.minimum_filter(height,3)>3
    blocked=edges|((mp&0x100)!=0)
    blocked=blocked.reshape(gh*6,2,gw*6,2).any((1,3))
    # Expand obstacles once by the projected 8-unit player footprint.
    ry=round(4*math.sin(math.radians(angle)))
    y,x=np.ogrid[-ry:ry+1,-4:5]
    blocked=ndimage.maximum_filter(blocked,footprint=(y/ry)**2+(x/4)**2<=1.12)
    blocked[:6]=blocked[-6:]=True
    blocked[:,:6]=blocked[:,-6:]=True
    free=largest_area(~blocked)
    runs=walk_rows(free)
    assert len(runs)+2*gw*gh<=78000
    # Only route planning uses the coarser grid. Do not join centers whose
    # connecting segment clips a diagonal wall.
    nodes=free[3::6,3::6].copy()
    for axis in (0,1):
        a=np.moveaxis(nodes,axis,0)
        clear=np.moveaxis(ndimage.minimum_filter1d(free,7,axis=axis),axis,0)[6::6,3::6]
        a[1:]&=~(a[:-1]&~clear)
    nodes=largest_area(nodes)
    near=ndimage.distance_transform_edt(~nodes,return_distances=False,return_indices=True)
    floor=height[6::12,6::12]
    depth=layers[6:gh*12:12,6:gw*12:12].astype('i4')
    layer=np.log2(np.where(depth,depth&-depth,32768)).astype('u1')
    nav=np.where(nodes,floor.clip(0,254),255).astype('u1')
    return nav,layer,near,free,runs

def level_info(level,diff='Medium'):
    b=(game/level['Realm'+diff]).read_bytes()
    assert b[:4]==b'ABCD' and b[4] in (46,47)
    name=b[47:].split(b'\0')[0].decode().lower()
    return b,name

def realm(b,nav,near,free):
    angle,goal=struct.unpack_from('<hd',b,37)
    sine=math.sin(math.radians(angle))
    gh,gw=nav.shape
    def point(x,z):
        x,y=round(x/2),round(z*sine/2)
        i,j=min(gh-1,max(0,y//6)),min(gw-1,max(0,x//6))
        if not (0<x<gw*6 and 0<y<gh*6) or nav[i,j]==255 or not free[y,x]:
            i,j=near[:,i,j];x,y=int(j)*6+3,int(i)*6+3
        return x,y
    def xyz(a):
        x,y,z=struct.unpack_from('<ddd',b,a)
        if 1<x<3100 and 1<z<3100 and (y==0 or .01<y<510):
            return x,z
    actors=[];loot=[];barrels=[];start=[]
    # A CPerson ends in a length-prefixed logic path. The first instance of
    # each base class adds 40 bytes. Dispensers embed a separate first record.
    for m in re.finditer(rb'res/logics/',b):
        a=m.start()
        for size in (84,124,164):
            p=a-size
            if b[p-3]!=31 and not (size==164 and b[p-3]==0):continue
            loc=xyz(p)
            if not loc:continue
            kind=b[a-7]
            assert kind<70
            hp=struct.unpack_from('<h',b,p+52)[0]
            gun=b[p+72]
            actors.append((*point(*loc),kind,gun,min(255,max(30,hp))))
            break
        else:raise ValueError((a,b[a:a+25]))
    for m in re.finditer(rb'[\x2c\x24\x17]',b):
        i=m.start()
        if i+75>len(b):continue
        tag=b[i]
        loc=xyz(i+(45 if tag==44 else 3))
        if not loc:continue
        x,z=loc
        if x>gw*12+12 or z*sine>gh*12+12:continue
        if tag==23:
            barrels.append((*point(x,z),0,0,0))
            continue
        stock=struct.unpack_from('<20h',b,i+(3 if tag==44 else 35))
        if tag==44:
            if stock[5]==1:start.append((*point(x,z),stock))
        elif min(stock)>=0 and max(stock)<10000 and any(stock):
            # One entry per nonempty supply slot, maintaining mixed pickups.
            for slot,quantity in enumerate(stock):
                if quantity:loot.append((*point(x,z),slot,0,quantity))
    assert len(start)==1 and len(actors)<=112 and len(actors)+len(loot)+len(barrels)<=256
    sx,sy,initial=start[0]
    record=struct.pack('<6H20h',sx,sy,round(goal),len(actors),len(loot),len(barrels),*initial)
    record+=b''.join(struct.pack('<HHBBH',*a) for a in actors+loot+barrels)
    assert len(record)<=4096
    return record.ljust(4096,b'\0')

def bake():
    temp=dest/'MAPS.NEW'
    with temp.open('wb') as f:
        f.write(bytes(512));index=[]
        for level in levels:
            b,name=level_info(level)
            sak=Sak('hoods/'+name+'.sak')
            key='hoods/'+name+'/'+name
            image,mask=compose(sak,key)
            nav,layer,near,free,runs=terrain(sak,key,struct.unpack_from('<h',b,37)[0])
            pal,raw=tiles(image,mask)
            w,h=image.size;gh,gw=nav.shape
            index.append(f.tell())
            print(name,w,h,len(runs),'collision bytes',flush=True)
            f.write(struct.pack('<5H',w,h,gw,gh,len(runs)).ljust(512,b'\0'))
            for diff in ('Easy','Medium','Hard'):
                data,k=level_info(level,diff)
                assert name==k
                f.write(realm(data,nav,near,free))
            f.write(pal);f.write(nav.tobytes());f.write(layer.tobytes());f.write(runs)
            f.write(bytes(-f.tell()%512));f.write(raw)
        f.seek(0);f.write(struct.pack('<4s23I',b'P1M3',*index))
    temp.replace(dest/'MAPS.BIN')
if __name__=='__main__':bake()
