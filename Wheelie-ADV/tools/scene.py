"""Unity scene transforms and SpriteAtlas decoding (coordinates: x right, y up)."""
from unity import load,work,collections
import math,struct,functools
from PIL import Image,ImageDraw
import numpy as np

def objects(k):
    return next(iter(load(k).files.values()))

class Scene:
    def __init__(self,file):
        self.file=objects(file)
        self.db=db=self.file.objects
        self.ext=[file]+[x.path for x in self.file.externals]
        self.name={o.path_id:o.peek_name() for o in db.values() if o.type.name=='GameObject'}
        self.transform={}
        self.parent={}
        self.parts=collections.defaultdict(dict)
        self.mat={}
        self.path={}
        nodes={}
        for i,o in db.items():
            if o.type.name=='Transform':
                d=o.read_typetree()
                j=d['m_GameObject']['m_PathID']
                nodes[i]=j
                self.transform[j]=d
            elif o.type.name in ('SpriteRenderer','CircleCollider2D','EdgeCollider2D','BoxCollider2D','Rigidbody2D','WheelJoint2D'):
                j=struct.unpack_from('<q',o.get_raw_data(),4)[0]
                self.parts[j][o.type.name]=o
        for j,d in self.transform.items():self.parent[j]=nodes.get(d['m_Father']['m_PathID'],0)
        for j in self.transform:self.world(j)
    def world(self,j):
        if j in self.mat:return self.mat[j]
        d=self.transform[j]
        x,y,z=d['m_LocalPosition'].values()
        a,b,c,w=d['m_LocalRotation'].values()
        sx,sy,sz=d['m_LocalScale'].values()
        m=np.array([[(1-2*(b*b+c*c))*sx,2*(a*b-w*c)*sy,2*(a*c+w*b)*sz,x],
                    [2*(a*b+w*c)*sx,(1-2*(a*a+c*c))*sy,2*(b*c-w*a)*sz,y],
                    [2*(a*c-w*b)*sx,2*(b*c+w*a)*sy,(1-2*(a*a+b*b))*sz,z],[0,0,0,1]])
        p=self.parent[j]
        if p:
            m=self.world(p)@m
            self.path[j]=self.path[p]+'/'+self.name[j]
        else:self.path[j]=self.name[j]
        self.mat[j]=m
        return m
    def part(self,j,t):
        item=self.parts[j].get(t)
        if item:return item.read_typetree()
    def sprite(self,j):
        o=self.parts[j].get('SpriteRenderer')
        if not o:return
        b=o.get_raw_data()
        if not b[12]:return
        d=o.read_typetree()
        s=d['m_Sprite']
        if s['m_PathID'] and d['m_Enabled']:
            return self.ext[s['m_FileID']],s['m_PathID'],d

@functools.lru_cache(maxsize=22)
def art(k=1):
    file=objects(f'sharedassets{k}.assets')
    return file,{o.peek_name():o.path_id for o in file.objects.values() if o.type.name=='Sprite'}

@functools.lru_cache(maxsize=3400)
def spr(i,k=1):
    file,lookup=art(k)
    if isinstance(i,str):i=lookup[i]
    s=file.objects[i].read()
    im=s.image.convert('RGBA')
    p=s.m_RD.textureRectOffset
    x=s.m_Pivot.x*s.m_Rect.width-p.x
    y=im.height-(s.m_Pivot.y*s.m_Rect.height-p.y)
    return im,x,y,s.m_PixelsToUnits

def stamp(dst,layer,i,m,tag,scale=50,flip=False,flipy=False):
    im,x,y,unit=spr(i)
    a=np.array([[scale,0,dst.width/2],[0,-scale,dst.height/2],[0,0,1]])
    a=a@m@np.diag([(-1 if flip else 1)/unit,(1 if flipy else -1)/unit,1])@np.array([[1,0,-x],[0,1,-y],[0,0,1]])
    if abs(np.linalg.det(a))<1e-8:return
    corners=(a@np.array([[0,im.width,0,im.width],[0,0,im.height,im.height],[1,1,1,1]]))[:2]
    l,t=np.floor(corners.min(axis=1)).astype(int)
    r,b=np.ceil(corners.max(axis=1)).astype(int)
    l,t,r,b=max(l,0),max(0,t),min(dst.width,r),min(dst.height,b)
    if r<=l or b<=t:return
    a[0,2]-=l;a[1,2]-=t
    patch=im.transform((r-l,b-t),Image.Transform.AFFINE,np.linalg.inv(a)[:2].flatten(),Image.Resampling.BICUBIC)
    dst.alpha_composite(patch,(l,t))
    if tag>=0:layer.paste(tag,(l,t,r,b),patch.getchannel('A').point(lambda v:255 if v>80 else 0))

def indexed(dst,layer,size):
    dst=dst.resize(size,Image.Resampling.LANCZOS)
    tags=np.asarray(layer.resize(size,Image.Resampling.NEAREST),dtype='uint16')
    lum=np.asarray(dst.convert('L'),dtype='uint16')
    alpha=np.asarray(dst.getchannel('A'),dtype='uint16')
    lum=np.minimum(7,(lum+15)//34)
    bits=tags*8+lum
    bits[alpha<78]=0
    return bits.astype('u1').tobytes()

def portrait_refs(female):
    b=objects('level1').objects[1531 if female else 1253].get_raw_data()
    return {i:j for i in range(32,len(b)-11,4) if struct.unpack_from('<i',b,i)[0]==2 and
            (j:=struct.unpack_from('<q',b,i+4)[0]) in art()[0].objects and art()[0].objects[j].type.name=='Sprite'}

if __name__=='__main__':
    rows=[(str(off),i,1) for off,i in portrait_refs(0).items() if off<1190 or 2129<off<2289 or off>=4100]
    rows+=[(k,k,j) for j in (1,2,7) for k in art(j)[1] if k.startswith(('imgTrack','btn','Button','imgVisor','imgEngine','imgLight','Wheel1','Rim0'))]
    sheet=Image.new('RGB',(960,((len(rows)+11)//12)*78),'#828997');d=ImageDraw.Draw(sheet)
    for k,(n,i,j) in enumerate(rows):
        im=spr(i,j)[0].copy()
        im.thumbnail((74,61))
        x=k%12*80;y=k//12*78
        sheet.paste(im,(x,y),im);d.text((x,y+61),n[:14],fill='black')
    sheet.save(work/'items.png')
