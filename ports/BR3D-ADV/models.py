"""Fit the supplied scene into an indexed, textured mesh bank for ESP32-S3."""
import struct
import sys
from functools import lru_cache
import numpy as np
from PIL import Image,ImageEnhance
from scipy.spatial import cKDTree
import fast_simplification as fs
from assets import pack,work,dest,extract,texture,sound
from scene import Scene
from skin import bake_skin

if '--cached' not in sys.argv:
    extract()
scene=Scene(pack)
nodes=scene.nodes
cams=scene.cameras()
images=[]
textures={}
meshes=[]
stats=[]


def sources(obj):
    with (work/(obj+'.mesh')).open('rb') as f:
        for name in (work/(obj+'.names')).read_text('utf8').splitlines():
            mat=f.read(int.from_bytes(f.read(4),'little')).decode()
            n,k=struct.unpack('<II',f.read(8))
            def floats(w):return np.frombuffer(f.read(n*w*4),'<f4').reshape(n,w).astype(float)
            v,norm,uv=floats(3),floats(3),floats(2)
            ix=np.frombuffer(f.read(4*k),'<i4').reshape(-1,3)
            yield name,mat,v,norm,uv,ix


@lru_cache(None)
def surface_maps(obj):
    return (work/(obj+'.maps')).read_text('utf8').splitlines()

def mapped(obj,i,fallback=(12,10,8)):
    key=surface_maps(obj)[i]
    return fallback if key=='-' else key

def tex(key,size=32):
    if isinstance(key,tuple):size=1
    if key not in textures:
        if isinstance(key,tuple):
            im=Image.new('RGB',(1,1),key)
        elif key=='@face':
            src=texture('smoking dude12_smoker dude.png')
            face=src.crop((.04*src.width,.625*src.height,.34*src.width,.975*src.height))
            im=face.resize((size,size),Image.Resampling.LANCZOS)
            im=ImageEnhance.Contrast(im).enhance(1.23)
        elif key=='@ivory':
            src=texture('signature machine2_keyboard base.png')
            im=src.crop((0,src.height//2,src.width,src.height)).resize((8,8))
        else:
            im=texture(key).resize((size,size),Image.Resampling.LANCZOS)
            if 'felt' in key:im=ImageEnhance.Contrast(im).enhance(2.4)
            if 'metal' in key.lower() or 'wood worn' in key or 'sheet base' in key:
                im=ImageEnhance.Contrast(im).enhance(1.65)
            if 'mp_shell blank' in key:im=ImageEnhance.Brightness(im).enhance(1.65)
            if 'pill box label' in key:
                # Spend most of the atlas on the small lettering of the cover.
                src=texture(key)
                face=src.crop((.345*src.width,.50*src.height,.685*src.width,.995*src.height))
                im.paste(face.resize((22,32),Image.Resampling.LANCZOS),(0,0))
            if key=='double nothing machine1_yes no.png':
                # Pack the two printed faces vertically at full texture width.
                src=texture(key)
                for j,top in enumerate((.07,.60)):
                    label=src.crop((.1*src.width,top*src.height,.78*src.width,(top+.2)*src.height))
                    im.paste(label.resize((32,14),Image.Resampling.LANCZOS),(0,14*j))
                im.paste(src.getpixel((0,0)),(0,28,32,32))
        textures[key]=len(images)
        images.append(im)
    return textures[key]


def simplify(v,n,uv,t,budget):
    if len(t)<=budget:return v,n,uv,t
    # Weld split normals before decimation. Map UVs and hard edges back from
    # the closest original corner on the same side of each reduced triangle.
    points,inv=np.unique(v.round(4),return_inverse=True,axis=0)
    faces=inv.ravel()[t]
    verts,tris=fs.simplify(points,faces.astype(np.int32),target_count=budget,agg=9)
    if not len(tris) or len(tris)>budget*1.6:
        faces=t[np.linspace(0,len(t)-1,budget,dtype=int)]
        used,local=np.unique(faces,return_inverse=True)
        return v[used],n[used],uv[used],local.reshape(-1,3)
    _,near=cKDTree(v).query(verts,k=min(len(v),7))
    a,b,c=verts[tris].transpose(1,0,2)
    tn=np.cross(c-a,b-a)
    tn/=np.maximum(np.linalg.norm(tn,axis=1,keepdims=True),1e-6)
    cand=near[tris]
    dist=np.linalg.norm(v[cand]-verts[tris][:,:,None,:],axis=3)
    score=dist-.12*np.einsum('iabk,ik->iab',n[cand],tn)
    selected=np.take_along_axis(cand,score.argmin(2)[:,:,None],axis=2)[:,:,0]
    pairs,tri=np.unique(np.stack((tris,selected),axis=-1).reshape(-1,2),axis=0,return_inverse=True)
    return verts[pairs[:,0]],n[pairs[:,1]],uv[pairs[:,1]],tri.reshape(-1,3)


def group(title,parts,bounds=None):
    # Keep the original triangles, but bound the runtime projection buffer.
    # Skinned vertices have a fixed order in ACTORS.BIN.
    split=[]
    for mat,v,n,uv,t in parts:
        if not len(t):continue
        if len(v)<=304:
            split.append((mat,v,n,uv,t))
            continue
        assert title not in ('hands','pump','tray','briefcase')
        while len(t):
            low,high=1,min(len(t),640)
            while low<high:
                mid=(low+high+1)//2
                if len(np.unique(t[:mid]))<=256:low=mid
                else:high=mid-1
            ix,local=np.unique(t[:low],return_inverse=True)
            split.append((mat,v[ix],n[ix],uv[ix],local.reshape(-1,3)))
            t=t[low:]
    parts=split
    block=bytearray(struct.pack('<HH',len(parts),0))
    vc=fc=0
    for mat,v,n,uv,t in parts:
        if len(v)>304:raise ValueError((title,len(v)))
        vc+=len(v);fc+=len(t)
        glass={'counter':1,'defib1':2}.get(title,0) if mat==textures.get((0,5,0)) else 0
        if glass:assert len(v)<=64
        block+=struct.pack('<4H',len(v),len(t),mat,int(glass))
        light=np.clip(np.round(n*128),12,250)
        data=np.zeros((len(v),6),dtype='u1')
        if bounds is not None:
            low,span=bounds
            data[:,0]=v&255
            data[:,1]=v>>8
        else:
            low=v.min(0)
            span=np.maximum(np.ptp(v,axis=0),.0001)
            data[:,:3]=np.round((v-low)*255/span)
        block+=struct.pack('<6f',*low,*(span/255))
        if not glass and (uv.min()<-.01 or uv.max()>1.01):
            uv=(uv-uv.min(0))/np.maximum(1,np.ptp(uv,axis=0))
        data[:,3:5]=(np.clip(uv,0,1)*255).round()
        data[:,5]=light
        block+=data.tobytes()+np.asarray(t,dtype='u1' if len(v)<=256 else '<u2').tobytes()
        block+=bytes(-len(block)%4)
    meshes.append(block)
    stats.append((title,vc,fc,len(block)))


def lit(n,base=.19,amount=.96,light=(-.4,.84,.35)):
    return base+amount*np.maximum(0,n@light)


for obj in ['face','hurt','hands']:
    parts=[]
    for part,mat,v,n,uv,t in sources(obj):
        if mat=='skin':
            matid=tex('dealer head rigged1_skin' if obj=='face' else 'dealer head crushed test1_skin',64 if obj=='face' else 32)
            budget=765 if obj=='face' else 540
        elif mat=='Material.001': matid=tex((241,205,158));budget=220
        elif obj=='hands': matid=tex('dealer hands on table1_skin');budget=210
        else:matid=tex((13,7,5));budget=105
        v,n,uv,t=simplify(v,n,uv,t,budget)
        if obj=='face':v+=np.array([0,.8,0])
        if obj=='hands':
            # Each mesh in the pair has its own animated parent in main.scn.
            side=801 if v[:,2].mean()<0 else 854
            v=v*[-1,1,-1]+nodes[side][1][:3,3]+[-1.2,0,(-1.5 if side==801 else 1.8)]
        parts.append((matid,v,lit(n,.048,1.05,(.4,.84,-.35)),uv,t))
    group(obj,parts)

# The first-person model includes the gripping hands and separate barrel.
pump=[]
tray=[]
for section in ['body','barrel','grip']:
    parts=[]
    for part,mat,v,n,uv,t in sources('arms'):
        kind='barrel' if part=='shotgun parent_004' else 'grip' if 'hand' in part else 'body'
        if kind!=section:continue
        metal='metal' in mat
        matid=tex('shotgun with hands2_metal24 pump action painted2' if metal else 'dealer hands on table1_skin' if kind=='grip' else 'shotgun with hands2_wood')
        budget=165 if 'forearm' in part or kind=='grip' else 340 if len(t)>500 else 110
        v,n,uv,t=simplify(v,n,uv,t,budget)
        shade=lit(n,.24,1.18,(-.2,.95,.25)) + (.3 if metal else .06)
        dst=pump if 'forearm' in part or 'shotgun_left' in part else parts
        dst.append((matid,v,shade,uv,t))
    group(section,parts)

cutters=[[],[],[],[]]
for obj in ['table','room','shell','counter','case','wires']:
    parts=[]
    for i,(part,mat,v,n,uv,t) in enumerate(sources(obj)):
        if obj=='table':
            if not (part=='main tabletop' or 'items' in part or 'hacksaw' in part or 'compartment_shells' in part or i in (23,49)):continue
            if 'felt' in mat and 'radius' not in mat:continue
            if part=='compartment_shells' and 'felt' not in mat:continue
            matid=tex('tabletop standalone export2_tabletop felt shotgun radius with lines greyed out.png',128) if 'felt' in mat else tex(mapped(obj,i),32 if 'wood' in mat else 16)
            v=(v-[ -50.61261,7.991428,19.4984])*[-1,1,-1]+nodes[528][1][:3,3]
            n*=(-1,1,-1)
            if 'felt' in mat:
                uv=np.stack((.5-(v[:,2]+.04)/18.1,.5+(v[:,0]+1.74)/20.6),axis=1)
            budget=185 if 'wood' in mat else 110
        elif obj=='room':
            if part=='Plane_007':
                matid=tex('backroom blockout6_brick' if 'brick' in mat else 'backroom blockout6_concrete dark',16)
                budget=30
            elif part.startswith('TCom_') or part=='boombox':
                matid=tex('backroom blockout6_boombox' if part=='boombox' else 'backroom blockout6_TCom_AudioEquipment0039',8)
                budget=32
            elif part in ('BezierCurve_001','BezierCurve_002','BezierCurve_005','BezierCurve_006'):
                matid=tex('backroom upper cables1_rough steel',8);budget=32
            elif part.startswith('Cylinder_') and v[:,1].mean()>6:
                matid=tex('backroom blockout6_fixture',8);budget=32
            else:continue
            v=v*[-1,1,-1]+nodes[1217][1][:3,3]
            n*=(-1,1,-1)
        elif obj=='shell':
            matid=tex(mapped(obj,i),16)
            budget=32
        elif obj=='counter':
            if 'broken' in part or 'hoist' in part or 'blade parent' in part: continue
            matid=tex((0,5,0) if i in (1,14) else mapped(obj,i,(126,32,14) if 'wire' in mat else (12,10,8)),64 if i==0 else 16)
            budget=195 if i==0 else 76 if 'health counter' in part else 19
            v=v*[-1,1,-1]+nodes[1229][1][:3,3]
            n*=(-1,1,-1)
            if i in (1,14):
                if i==14:
                    # The other two triangles are a vent behind the console.
                    t=t[v[t,2].mean(1)<10.55]
                    keep,t=np.unique(t,return_inverse=True)
                    t=t.reshape(-1,3)
                    v,n=v[keep],n[keep]
                uv=(v[:,:2].max(0)-v[:,:2])/np.ptp(v[:,:2],axis=0)
                # The low-poly cutter casing can protrude past its inset.
                v+=[0,.008,-.022 if i==1 else -.185]
        elif obj=='case':
            matid=tex(mapped(obj,i),8);budget=22
        else:
            matid=tex('backroom upper cables1_rough steel',8);budget=80
            v+=nodes[1484][1][:3,3]+[0,13,0]
        v,n,uv,t=simplify(v,n,uv,t,budget)
        shade=lit(n,.23,.7)
        if obj=='room':shade*=.44
        if obj=='table':shade*=.58 if 'felt' in mat else 1.08
        if obj=='shell':shade=lit(n,.45,.95)
        if obj=='counter' and i!=1:shade=lit(n,.37,.81,(-.34,.83,-.44))
        if obj=='counter' and part.startswith('defib cutter'):
            idx=int('player' in part)+2*int('blade' in part)
            cutters[idx].append((matid,v-[0,4.03,0],shade+.25,uv,t))
        elif part=='compartment_shells':tray.append((matid,v,shade,uv,t))
        else:parts.append((matid,v,shade,uv,t))
    group(obj,parts)

def carton(v):
    # Welding both paper layers used to punch holes through the label.
    # Use the outer extents with separate UV islands for the six faces.
    corners=np.array([[i&1,(i>>1)&1,(i>>2)&1] for i in range(8)])
    order=[2,3,7,6, 4,5,1,0, 0,1,3,2, 6,7,5,4, 0,2,6,4, 5,7,3,1]
    xyz=v.min(0)+corners[order]*np.ptp(v,axis=0)
    normal=np.repeat([[0,1,0],[0,-1,0],[0,0,-1],[0,0,1],[-1,0,0],[1,0,0]],4,axis=0)
    coords=[]
    for left,right in [(.01,.68),(.70,.83),(.69,.83),(.85,.98),(.69,.83),(.85,.98)]:
        top=.01 if left<.1 else .51
        coords.extend([(left,.98),(left,top),(right,top),(right,.98)])
    tri=np.vstack([np.array([[0,1,2],[0,2,3]])+i for i in range(0,24,4)])
    return xyz,normal,np.array(coords),tri

items=['hacksaw','magnifying glass','beer can','cigarette box','handcuffs','expired medicine','burner phone','adrenaline','inverter','zippo']
for index,prefix in enumerate(items):
    parts=[]
    obj='extra' if 5<=index<=8 else 'items'
    for i,(part,mat,v,n,uv,t) in enumerate(sources(obj)):
        if not part.startswith(prefix):continue
        if 'lens' in part or 'box_cigarette' in part:continue
        key=mapped(obj,i,(126,32,14) if 'wire' in mat else (12,10,8) if 'void' in mat else mapped('table',2))
        if 'BronzeBare' in key:key=mapped('shell',0)
        if 'wood worn' in key:key=mapped('table',1)
        if 'health counter metal' in key:key=mapped('counter',0)
        if 'worn bare darkened' in key:key=mapped('table',2)
        if 'Heavy_MediumRust' in key:key=mapped('saw',2)
        size=32 if mat in ('beer label','cig box front','burner phone','inverter','Material') else 16
        budget=48 if len(t)>300 else 19
        if obj=='items' and i==9:budget=len(t)
        if obj=='extra' and i==14:budget=36
        if obj=='extra' and i in (0,3):v,n,uv,t=carton(v)
        else:v,n,uv,t=simplify(v,n,uv,t,budget)
        # Reproject the printed faces after decimation. Vertices at a seam
        # can otherwise pick UVs on opposite sides of the original atlas.
        if obj=='extra':
            x,y,z=v.T
            if i==0:
                uv=np.c_[.26-(z+3.09)*.30,.53+(x+.70)*.195]
                uv[n[:,1]<.5]=[.69,.2]
            elif i==2:
                uv=np.c_[.26-(z+3.09)*.30,.48-(x+.79)*.185]
                outer=n[:,1]>0
                uv[outer,0]=.72+(z[outer]+3.09)*.24
            elif i in (13,16):
                uv=np.c_[.50+(x-.093)*.322,.46+(z-4.635)*.484]
            elif i==14:
                uv=np.c_[.5+(x-.093)*.30,.5+(z-4.635)*.50]
            uv=np.clip(uv,0,1)
        shade=lit(n,.32,1.08)
        if prefix=='burner phone':shade=.85+.65*abs(n[:,1])
        if prefix in ('inverter','expired medicine'):shade=lit(n,.25,.68)
        parts.append((tex(key,size),v,shade,uv,t))
    xyz=np.vstack([x[1] for x in parts])
    center=(xyz.min(0)+xyz.max(0))/2;center[1]=xyz[:,1].min()
    scale=min(1.,3.35/np.ptp(xyz,0).max())
    if prefix=='burner phone':assert len(parts)==3
    for _,v,_,_,_ in parts:
        v-=center
        if index==1:v[:]=v[:,[2,1,0]]*[1,1,-1]
        v*=scale
    group(prefix,parts)

def export(file):
    # RGB565 lighting ramps provide 32 shades per texel.
    pixels=np.vstack([np.asarray(im).reshape(-1,3) for im in images])
    palette=Image.fromarray(pixels[None,:,:]).quantize(256,dither=Image.Dither.NONE)
    colors=np.array(palette.getpalette()).reshape(-1,3)
    raw=bytearray(b'BRM2'+bytes(sum(pack.rounds(),[])))
    for name in ['home','enemy','shell compartment','player item grid left','player item grid right',
                 'enemy items','health counter','cash briefcase','briefcase','enemy cuffs close']:
        x,y,z,p,yaw,roll,fov=cams[name]
        raw+=struct.pack('<6f',x,y,z,np.deg2rad(p),np.deg2rad(-90-yaw),67.5/np.tan(np.deg2rad(fov/2)))
    for i in [*range(593,622,4),*range(625,640,2)]:
        raw+=struct.pack('<3f',*nodes[i][1][:3,3])
    for level in range(32):
        rgb=(colors*(level/16)*[1.12,.88,.71]).clip(0,255).astype('u2')
        r,g,b=rgb.T
        raw+=(((r>>3)<<11)|((g>>2)<<5)|(b>>3)).astype('>u2').tobytes()
    assert len(images)<=64 and len(meshes)<=43
    raw+=bytes([im.width.bit_length()-1 for im in images]).ljust(64,b'\xff')
    raw+=palette.tobytes()
    raw+=bytes(-len(raw)%4)
    raw+=b''.join(meshes)+bytes(4*(43-len(meshes)))
    print(file,len(images),'textures',len(raw),'bytes',sum(v[2] for v in stats),'triangles')
    assert len(raw)<=16944+168400
    if file=='FRONT.BIN':assert len(raw)<=16944+74000
    (dest/file).write_bytes(raw)
    images.clear();textures.clear();meshes.clear();stats.clear()

case=[[],[],[],[]]
for i,(part,mat,v,n,uv,t) in enumerate(sources('machine')):
    if part.startswith('Plane'):continue
    section={'briefcase hinge':1,'briefcase latch_left':2,'briefcase latch_right':3}.get(part,0)
    key=mapped('case',0) if 'carbon' in mat else mapped('machine',i)
    v,n,uv,t=simplify(v,n,uv,t,76 if section<2 else 32)
    case[section].append((tex(key,32 if 'dollar' in mat else 16),v*[-1,1,-1],lit(n,.45,1.1),uv,t))
for i,parts in enumerate(case):group('cash'+str(i),parts)
group('form',[(tex('release form patched2_release',64),v,lit(n,.55,.75),uv,t) for _,_,v,n,uv,t in sources('paper')])
group('pump',pump)
group('tray',tray)
for i,parts in enumerate(cutters):group('defib'+str(i),parts)
buttons=[[],[],[],[]]
for i,(_,mat,v,n,uv,t) in enumerate(sources('double')):
    v,n,uv,t=simplify(v,n,uv,t,58)
    key=mapped('double',i)
    if i>=3:
        face=n[:,2]>.9
        front=uv[face]
        uv[:]=.94
        uv[face]=((front-front.min(0))/np.ptp(front,axis=0)*[31,13]+[.4,14*(i-3)+.4])/32
    buttons[[0,1,1,2,3][i]].append((tex(key,32 if i>=3 else 16),v,lit(n,.55,.88),uv,t))
for i,parts in enumerate(buttons):group('double'+str(i),parts)
saw=[[],[]]
for i,(_,mat,v,n,uv,t) in enumerate(sources('saw')):
    v,n,uv,t=simplify(v,n,uv,t,72)
    saw[int(i==3)].append((tex(mapped('table',2) if i==1 else mapped('saw',i),16),v,lit(n,.51,.95),uv,t))
for i,parts in enumerate(saw):group('saw'+str(i),parts)
parts=[]
for i,(_,mat,v,n,uv,t) in enumerate(sources('sign')):
    if i<28 or i>29:continue
    v,n,uv,t=simplify(v,n,uv,t,100)
    parts.append((tex(mapped('sign',i),16),v,lit(n,.28,.59),uv,t))
# A shared keycap fits all 26 letters. Make the top and the bevel separate
# so the bright faces still read at 9–12 pixels per key.
_,_,v,_,_,_=next(sources('sign'))
width,height,length=np.ptp(v,axis=0)
ring=np.array([[-1,-1],[1,-1],[1,1],[-1,1]])
cap=[];faces=[];shades=[]
for j,(widthScale,y,shade) in enumerate(((1,.45,.24),(.97,1.30,.51),(.80,height-.10,.87))):
    for x,z in ring:
        cap.append([x*width*widthScale*.5,y,z*length*widthScale*.5])
        shades.append(shade)
    if j:
        for k in range(4):
            a,b=(j-1)*4+k,(j-1)*4+(k+1)%4
            faces.extend([[a,a+4,b],[b,a+4,b+4]])
faces.extend([[8,9,10],[8,10,11]])
parts.append((tex('@ivory',8),np.array(cap),np.array(shades),np.tile((ring+1)*.5,(3,1)),np.array(faces)))
for obj,idx,budget in [('lid',0,62),('writer',1,38)]:
    _,_,v,n,uv,t=list(sources(obj))[idx]
    v,n,uv,t=simplify(v,n,uv,t,budget)
    parts.append((tex(mapped('sign',28),16),v,lit(n,.44,.74),uv,t))
assert len(parts)==5
group('keyboard',parts)
for i,(_,mat,v,n,uv,t) in enumerate(sources('paddles')):
    if i not in (0,2):continue
    v,n,uv,t=simplify(v,n,uv,t,95)
    group('pad',[(tex(mapped('paddles',i),16),v,lit(n,.35,1.1),uv,t)])
parts=[]
for _,mat,v,n,uv,t in sources('orange'):
    v,n,uv,t=simplify(v,n,uv,t,40)
    parts.append((tex('orange3_orange1',16),v,lit(n,.55,1.15),uv,t))
group('orange',parts)
export('WORLD.BIN')

# The walk and the ending share another mesh bank, swapped at the doorway.
doors=[[],[]]
for obj in ['rest','club','leg','car']:
    parts=[]
    for i,(part,mat,v,n,uv,t) in enumerate(sources(obj)):
        key=(103,89,72)
        amount=.82
        budget=75
        size=32
        dst=parts
        if obj in ('rest','club'):
            v=v*[-1,1,-1]+[-3.48,0,0]
            n*=(-1,1,-1)
            if obj=='rest':
                if i>32 or 26<=i<=31:continue
                key={'metal door':'restroom1_metal door','tiles broken':'restroom1_tiles broken',
                     'tiles normal':'restroom1_tiles normal','stall door':'restroom1_stall door',
                     'heavy rust':'restroom1_metal sheet','marble512':'restroom1_marble png',
                     'marble512_2':'restroom1_marble png2','ceramic 512':'restroom1_ceramic 512',
                     'emission bathroom':(251,241,172),'mirror':(74,76,71),'pills':(222,108,30),
                     'pills label':(238,223,181)}.get(mat,key)
                if i<2:budget=350;size=64 if i==0 else 32
                if i in (8,9):dst=doors[0];size=64
            else:
                if i in (3,4,5,6,7,8,13,14,15,16) or 18<=i<=27:continue
                if i in (10,11,12):dst=doors[1]
                key={'bricks industrial':'lobby area blockout5_brick','wood floor':'lobby area blockout5_TCom',
                     'metal door':'lobby area blockout5_metal door','concrete dark':'lobby area blockout5_concrete',
                     'heavy rust':'lobby area blockout5_metal sheet'}.get(mat,key)
                budget=160 if i<3 or i==17 else 36
                if i in (0,10):size=64
                amount=.55
        elif obj=='leg':key='smoking dude12_smoker dude.png';size=64
        else:
            if 'shadow' in part:continue
            v=v*[-1,1,-1]+nodes[1449][1][:3,3]
            key=mapped(obj,i,(62,54,46))
            if i not in (0,8,36,39) and 'dollar' not in mat:size=16
            budget=295 if i==0 else 110
        if obj in ('rest','club') and isinstance(key,tuple) and surface_maps(obj)[i]!='-':
            key=mapped(obj,i)
            size=16
        v,n,uv,t=simplify(v,n,uv,t,budget)
        shade=lit(n,.42,amount)
        if 'emission' in mat:shade[:]=1.7
        dst.append((tex(key,size),v,shade,uv,t))
    group(obj,parts)
for i,d in enumerate(doors):group('door'+str(i),d)
actors=bake_skin(scene,'smoker',sources,group,tex)
parts=[]
for i,(part,mat,v,n,uv,t) in enumerate(sources('club')):
    if i not in (3,4,5,6,7):continue
    v=v*[-1,1,-1]+[-3.48,0,0]
    v,n,uv,t=simplify(v,n,uv,t,205)
    key='lobby area blockout5_window' if 'window' in mat else 'lobby area blockout5_brick' if 'brick' in mat else 'lobby area blockout5_metal sheet'
    parts.append((tex(key,32),v,lit(n,.95 if 'window' in mat else .23,.36),uv,t))
group('exterior',parts)
actors+=bake_skin(scene,'rescue',sources,group,tex)
for i,(_,mat,v,n,uv,t) in enumerate(sources('rescue')):
    if i>=2:break
    xf=np.fromfile(work/'rescue.pivot','<f4').reshape(-1,4,3)[i]
    v=(v-xf[0])@np.linalg.inv(xf[1:])
    v,n,uv,t=simplify(v,n,uv,t,113)
    group('paddle',[(tex('smoker dude revive player1_metal defib'),v,lit(n,.56,1.1),uv,t)])
parts=[];flesh=[]
for i,(_,mat,v,n,uv,t) in enumerate(sources('crt')):
    if i not in (3,4,5,7,10,11,12,13,14,15):continue
    key=mapped('crt',i,(25,56,39) if i==15 else (68,61,57))
    v=v*[-1,1,-1]+nodes[1267][1][:3,3]
    v,n,uv,t=simplify(v,n,uv,t,88)
    if i==14:flesh.append((tex(key),v-nodes[1291][1][:3,3],lit(n,.55,1.1),uv,t))
    else:parts.append((tex(key,16 if i in (4,5) else 32),v,lit(n,.55,1.1),uv,t))
group('crt',parts)
parts=[]
for i,(_,mat,v,n,uv,t) in enumerate(sources('rest')):
    if i not in (26,27,28):continue
    xf=np.fromfile(work/'rest.pivot','<f4').reshape(-1,4,3)[26]
    v=(v-xf[0])@np.linalg.inv(xf[1:])
    v,n,uv,t=simplify(v,n,uv,t,42)
    key=mapped('rest',i)
    parts.append((tex(key),v,lit(n,.61,1.1),uv,t))
group('pills',parts)
parts=[]
for _,mat,v,n,uv,t in sources('street'):
    v=v*.604+nodes[1442][1][:3,3]
    v,n,uv,t=simplify(v,n,uv,t,125)
    key='vehicle backdrop1_wooden' if 'wood' in mat else 'vehicle backdrop1_metal'
    parts.append((tex(key),v,lit(n,.4,.7),uv,t))
group('street',parts)
group('flesh',flesh)
_,_,v,n,uv,t=next(sources('smoker'))
xf=np.fromfile(work/'smoker.pivot','<f4').reshape(-1,4,3)[0]
v=(v-xf[0])@np.linalg.inv(xf[1:])
v,n,uv,t=simplify(v,n,uv,t,20)
group('cigarette',[(tex(mapped('smoker',0),8),v,lit(n,.8,.5),uv,t)])
export('CLUB.BIN')
(dest/'ACTORS.BIN').write_bytes(actors)

# The two waterfalls in menu.scn share the same falling mesh.
for segment in ('segment1','segment2','segment3'):
    parts=[]
    for name,mat,v,n,uv,t in sources('waterfall'):
        if name!=segment:continue
        brass=mat=='brass'
        key='brass texture_shell marking improved albedo' if brass else 'shell waterfall2_metal sheet '+('blue' if 'blue' in mat else 'red new')
        v,n,uv,t=simplify(v,n,uv,t,730 if brass else 475)
        parts.append((tex(key,32),v,lit(n,.18,1.35,(.58,.4,.7)),uv,t))
    group(segment,parts)
export('FRONT.BIN')

sky=Scene(pack,'heaven')
gates=[[],[],[]]
for i,(_,mat,v,n,uv,t) in enumerate(sources('gates')):
    if 13<=i<142:continue
    key='heaven1_TexturesCom_Rust' if i!=142 else (113,95,80)
    if i<2:
        xf=np.fromfile(work/'gates.pivot','<f4').reshape(-1,4,3)[i]
        v=(v-xf[0])@np.linalg.inv(xf[1:])
    else:v=v*1.29947+sky.nodes[73][1][:3,3]
    v,n,uv,t=simplify(v,n,uv,t,880 if i in (3,5) else 570 if i<3 else 138)
    gates[min(i,2)].append((tex(key,64),v,lit(n,.61,1.1),uv,t))
for i,parts in enumerate(gates):group('gate'+str(i),parts)
for _,mat,v,n,uv,t in sources('spikes'):
    group('spikes',[(tex('heaven1_TexturesCom_Rust',64),v,lit(n,.48,1.14),uv,t)])
for i,(_,mat,v,n,uv,t) in enumerate(sources('bird')):
    v,n,uv,t=simplify(v,n,uv,t,44)
    if i:v-=np.array([0,v[:,1].min() if i==2 else v[:,1].max(),v[:,2].mean()])
    group('bird',[(tex(mapped('bird',i),32),v,lit(n,.52,1.05),uv,t)])
export('SKY.BIN')
