"""Bake original .cut/.dat/.ifp scenes with their matching PS2 dialogue streams."""
from assets import *
import ctypes as ct, subprocess, sys, re, math
from scipy.signal import resample_poly
from scipy.spatial.transform import Rotation
import zlib

tmp=Path(os.environ['TEMP'])/'opencode'
names={'prolog1':706,'prolog3':708,'intro1a':703,'intro1b':704,'intro2a':705,'sweet1a':739,'sweet1b':740,'sweet1c':741}
names.update(sweet2a=742,sweet2b=743,sweet3a=744,sweet3b=745,sweet4a=746,sweet5a=747)
names.update(sweet6a=748,sweet6b=749,smoke1a=723,smoke1b=724,smoke2a=725,smoke2b=726)
exe=tmp/'sa-cine.dll'
if not exe.exists() or exe.stat().st_mtime<(root/'cine.cpp').stat().st_mtime:
    subprocess.run([tmp/'cru-zig/ziglang/zig.exe','c++','-std=c++17','-O3','-shared',root/'cine.cpp','-o',exe],check=True)
lib=ct.CDLL(str(exe))
lib.mesh.argtypes=[ct.c_void_p,ct.c_int,ct.c_void_p,ct.c_int,ct.c_float]
lib.begin.argtypes=[ct.c_void_p,ct.c_void_p,ct.c_float,ct.c_void_p]
lib.mesh.restype=lib.begin.restype=None
lib.setNear.argtypes=[ct.c_float]
lib.setNear.restype=None
player=img('player')
world.update(img('gta_int'));world.update(img('cutscene'))
blob=read('anim/cuts.img')
cuts={text(k):blob[i*2048:(i+(h or j))*2048] for i,j,h,k in
      struct.iter_unpack('<IHH24s',blob[8:8+32*struct.unpack_from('<I',blob,4)[0]]) if text(k).split('.')[0] in names}
del blob
def stream_audio(track,beats=None):
    iso=os.environ.get('SA_ISO') or next(Path('D:/Games').glob('*San Andreas*/*.iso'))
    with open(iso,'rb') as f:
        def block(at,n):f.seek(at);return f.read(n)
        p=block(16*2048+156,34)
        def entries(q):
            b=block(int.from_bytes(q[2:6],'little')*2048,int.from_bytes(q[10:14],'little'))
            j=0
            while j<len(b):
                n=b[j]
                if not n:j=(j//2048+1)*2048;continue
                v=b[j:j+n];j+=n
                yield v[33:33+v[32]].split(b';')[0],v
        def pos(path):
            q=p
            for name in path.split('/'):q=dict(entries(q))[name.encode()]
            return int.from_bytes(q[2:6],'little')*2048
        g,offset,size=struct.unpack('<B3xII',block(pos('AUDIO/CONFIG/TRAKLKUP.DAT')+track*12,12))
        assert g==7 or track in (175,184) and g==3
        a=pos('AUDIO/STREAMS/'+('BEATS' if g==3 else 'CUTSCENE')+'.PAK')+offset
        length,hz=struct.unpack('<II',block(a+8000,8))
        if beats is not None:
            for ms,key in struct.iter_unpack('<ii',block(a,8000)):
                if ms<=0:break
                beats.append((ms,key))
        assert hz==24000 and length*2<=size and not length%65536
        # A PS2 stream packet is two 64 KiB ADPCM planes followed by 4 KiB padding.
        n=length//65536
        assert size>=n*135168
        packets=np.frombuffer(block(a+8068,n*135168),'u1').reshape(n,135168)
        assert not packets[:,131072:].any()
        data=packets[:,:131072].reshape(n,2,65536).transpose(1,0,2).copy()
    # Standard PlayStation ADPCM: 16-byte blocks, stereo interleave 64 KiB.
    result=np.empty((2,length//16*28),'<i2')
    for channel,b in enumerate(data):
        x=y=0;j=0
        for line in b.reshape(-1,16).tolist():
            shift=line[0]&15
            c,d=((0,0),(60,0),(115,-52),(98,-55),(122,-60))[line[0]>>4]
            for byte in line[2:]:
                for code in (byte&15,byte>>4):
                    val=(((code if code<8 else code-16)<<12)>>shift)+((x*c+y*d+32)>>6)
                    y,x=x,max(-32768,min(32767,val));result[channel,j]=x;j+=1
    wave=resample_poly(result.mean(0),2,3)
    return np.clip(wave*min(2.5,29000/max(1,np.percentile(abs(wave),99.98))),-32767,32767).astype('<i2')

def tracks(b):
    data={}
    for m in re.finditer(b'NAME',b):
        p=m.start();key=text(b[p+8:p+36]);data[key]={}
        end=b.find(b'NAME',p+4)
        for mat in re.finditer(b'ANIM',b[p:end]):
            a=p+mat.start()
            size=struct.unpack_from('<I',b,a+4)[0]
            if size not in (40,44):continue
            name=text(b[a+8:a+36]).strip()
            bone=struct.unpack_from('<i',b,a+48)[0] if size==44 else -1
            st=a+8+size;kind,length=struct.unpack_from('<4sI',b,st)
            n={b'KRT0':8,b'KR00':5,b'KRTS':11}.get(kind)
            if not n or not length:continue
            seq=np.frombuffer(b,'<f4',length//4,st+8).reshape(-1,n)
            if bone>=0:data[key][bone]=seq
            data[key][name]=seq
    return data

def cameras(name):
    return [np.asarray([[float(v.rstrip('f')) for v in s.strip().strip(',').split(',')] for s in x.strip().splitlines()[1:] if s.strip()])
            for x in cuts[name+'.dat'].split(b'\0')[0].decode('latin1').split(';') if x.strip()][:4]
def curve(seq,t):
    i=max(0,min(len(seq)-2,int(np.searchsorted(seq[:,0],t,side='right'))-1))
    a,b=seq[i:i+2];u=min(1,max(0,(t-a[0])/max(.00001,b[0]-a[0])))
    p,q,r=a[1:].reshape(3,-1);s,h,_=b[1:].reshape(3,-1)
    if max(abs(r).max(),abs(h).max())>5000:return p if u<.5 else s
    return p*(1-u)**3+3*r*(1-u)**2*u+3*h*(1-u)*u*u+s*u**3
def view(cam,t):
    fov,roll,eye,point=(curve(q,t) for q in cam)
    eye[2]-=1;point[2]-=1
    f=point-eye;f/=max(.0001,np.linalg.norm(f))
    right=np.cross(f,[0,0,1]);right/=max(.0001,np.linalg.norm(right))
    up=np.cross(right,f);a=math.radians(roll[0])
    return np.array([right*math.cos(a)+up*math.sin(a),right*math.sin(a)-up*math.cos(a),f,eye],'f4'),78/math.tan(math.radians(float(fov[0])*.5))

class Scene:
    def __init__(self,name):
        self.name=name;self.cam=cameras(name);self.length=float(self.cam[0][-1,0])
        self.cfg=cuts[name+'.cut'].split(b'\0')[0].decode('latin1').lower().replace('\r','')
        self.origin=np.array(list(map(float,self.cfg.split('offset ')[1].splitlines()[0].split())))
        self.origin[2]+=1
        self.bitmaps={};self.objects=[];self.skeletons=[]
        self.subtitle=[s.split(',') for s in self.cfg.split('\ntext\n')[1].split('\nend')[0].splitlines()]
        anim=tracks(cuts[name+'.ifp'])
        for row in self.cfg.split('\nmodel\n')[1].split('\nend')[0].splitlines():
            _,model,key=map(str.strip,row.split(',')[:3])
            if key not in anim:print('missing track',key);continue
            if model=='csplay':
                shirt=('tshirt','tshirtmaddgrn') if name in ('sweet4a','sweet5a','sweet6a','sweet6b','cesar1a') or name.startswith('smoke') else ('vest','vest')
                for part,tex in [('cs_head','player_face'),('cs_hands','hands'),shirt,('jeans','jeansdenim'),('sneaker','sneakerbincblk')]:
                    self.actor(player[part+'.dff'],clothing(player,tex),anim[key],True)
            else:self.actor(world[model+'.dff'],txd(model),anim[key],False)
        self.scenery()
        self.atlas=np.array(list(self.bitmaps.values()),'u1')
        print(name,len(self.objects),'meshes',len(self.bitmaps),'materials',len(self.skeletons),'rigs',self.length,flush=True)
    def add(self,g,images,local,cj=False,dynamic=False):
        v,f,uv,m,mat,_=geometry(g)
        if not len(f) or not len(v) or not mat or max(m)>=len(mat):return
        slots=[]
        for key,col in mat:
            im=next(iter(images.values()),None) if cj else images.get(key)
            if self.name=='ride' and dynamic and col in ([60,255,0],[255,0,175]):
                base=(25,28,34) if col[0]==60 else (230,232,230)
                background=Image.new('RGBA',(128,128),base+(255,))
                if im:background.alpha_composite(im.resize((128,128)))
                im=background
            if im is None and key and dynamic:im=txd('vehicle').get(key)
            ident=(key,hash(im.tobytes())) if im else tuple(col)
            if ident not in self.bitmaps:
                if im is None:im=Image.new('RGBA',(1,1),tuple(col if col!=[255]*3 else [165,158,150])+(255,))
                self.bitmaps[ident]=np.asarray(im.resize((128,128),Image.Resampling.BILINEAR))
            slots.append(list(self.bitmaps).index(ident))
        idx=np.ascontiguousarray(np.column_stack([f,np.array(slots)[m]]),'<i4')
        pts=np.ascontiguousarray(np.column_stack([v,uv]),'<f4')
        bound=None
        if not dynamic:
            pts[:,:3]=local
            lo,hi=np.min(local,axis=0),np.max(local,axis=0)
            bound=(lo+hi)*.5,np.linalg.norm(hi-lo)*.5
        self.objects.append((pts,idx,local if dynamic else None,bound))
    def actor(self,blob,images,track,cj):
        bones=list(frames(blob));n=len(bones)
        mat=np.array([l for l,_,_,_ in bones]);worldmat=mat.copy()
        action=[]
        for i,(l,parent,name,h) in enumerate(bones):
            bone=struct.unpack_from('<i',h,4)[0] if h else -1
            seq=track.get(bone,track.get(name.strip()))
            if seq is not None:action.append((i,seq))
        def pose(t):
            indices=[];qs=[]
            for i,seq in action:
                j=min(len(seq)-1,seq[:,-1].searchsorted(t))
                lo,hi=seq[max(0,j-1)],seq[j]
                a=max(0,min(1,(t-lo[-1])/max(.00001,hi[-1]-lo[-1])))
                qs.append(lo[:4]*(1-a)+hi[:4]*(a if lo[:4]@hi[:4]>=0 else -a));indices.append(i)
                if len(lo)>5:mat[i,:3,3]=lo[4:7]*(1-a)+hi[4:7]*a
            if qs:mat[indices,:3,:3]=Rotation.from_quat(np.array(qs)).as_matrix().transpose(0,2,1)
            for k,(_,parent,_,_) in enumerate(bones):
                worldmat[k]=worldmat[parent]@mat[k] if parent>=0 else np.eye(4)
        self.skeletons.append(pose)
        gs=geometries(blob)
        for _,atom in chunks(sub(blob,16),20):
            frame,j=struct.unpack_from('<ii',sub(atom,1))
            if '_dam' in bones[frame][2] or '_vlo' in bones[frame][2]:continue
            g=gs[j];v=geometry(g)[0];s=sub(sub(g,3),0x116)
            if s:
                off=4+s[1];ids=array(s,'u1',4*len(v),off).reshape(-1,4)
                weights=array(s,'<f4',4*len(v),off+len(v)*4).reshape(-1,4)
                inv=array(s,'<f4',16*s[0],off+len(v)*20).reshape(-1,4,4).transpose(0,2,1).copy()
                inv[:,3,:]=[0,0,0,1]
                refs={struct.unpack_from('<I',h,4)[0]:i for i,(_,_,_,h) in enumerate(bones) if h}
                rootbone=max((h for _,_,_,h in bones),key=len);mapping=np.zeros(len(inv),int)
                for key,slot,_ in struct.iter_unpack('<III',rootbone[20:20+s[0]*12]):
                    if slot<len(mapping):mapping[slot]=refs.get(key,1)
                coords=np.column_stack([v,np.ones(len(v))])
                parts=[]
                for c in range(4):
                    valid=np.where(weights[:,c]>0)[0];bonesel=ids[valid,c]
                    if len(valid):
                        parts.append((valid,mapping[bonesel],np.einsum('ijk,ik->ij',inv[bonesel],coords[valid])*weights[valid,c,None]))
                def transform(dst,parts=parts):
                    dst.fill(0)
                    for ix,bn,coord in parts:dst[ix]+=np.einsum('ijk,ik->ij',worldmat[bn,:3,:],coord)
            else:
                def transform(dst,frame=frame,v=v):
                    dst[:]=v@worldmat[frame,:3,:3].T+worldmat[frame,:3,3]
            self.add(g,images,transform,cj,True)
    def scenery(self):
        center=self.origin
        def place(i,p):
            if i not in ide or max(abs(p[:3]-center))>(230 if self.name=='ride' else 155):return
            name,d=ide[i]
            if name.startswith('lod') or name+'.dff' not in world:return
            for g in geometries(world[name+'.dff']):
                v=geometry(g)[0];self.add(g,txd(d),v@rot(p[3:])+p[:3]-center)
        area={'prolog1':14,'intro1a':3,'intro2a':2,'sweet1b':1,'sweet1c':3,'sweet3a':1,'sweet5a':1,'sweet6a':1}.get(self.name,0)
        if area==0:
            for i,p in instances():place(i,p)
        else:
            for k,b in world.items():
                if not k.endswith('.ipl') or b[:4]!=b'bnry':continue
                n,at=struct.unpack_from('<I20xI',b,4)
                for row in struct.iter_unpack('<7f3i',b[at:at+40*n]):
                    if (row[8]&255)==area:place(row[7],np.array(row[:7]))
    def frame(self,t):
        m,lens=self.camera(t) if self.name=='ride' else view(self.cam,t)
        # The kitchen cut crosses a partition. Clip the wall on this shot.
        lib.setNear(.72 if self.name=='sweet6a' and 28.553<=t<35 else .055)
        im=np.full((88,200),0x8ddf if self.origin[2]<900 else 0x4208,'<u2')
        lib.begin(im.ctypes.data,m.ctypes.data,lens,self.atlas.ctypes.data)
        for act in self.skeletons:act(t)
        for pts,idx,transform,bound in self.objects:
            if bound:
                p,r=bound
                if m[2]@(p-m[3]) < -r:continue
            if transform:transform(pts[:,:3])
            lib.mesh(pts.ctypes.data,len(pts),idx.ctypes.data,len(idx),1.08 if transform else .99)
        return im

class Ride(Scene):
    """Scripted segment between PROLOG3 and the BMX, outside cuts.img."""
    def __init__(self):
        import scm
        self.name='ride';self.origin=np.array([2295.,-1315.,23.])
        self.bitmaps={};self.objects=[];self.skeletons=[]
        local={};self.shots=[];start=0
        for pc,_,name,a in scm.listing(2):
            if 1300<=pc<2106:
                if name in ('SET_LVAR_INT','SET_LVAR_TEXT_LABEL'):local[a[0]]=a[1]
                if name=='SET_LVAR_INT_TO_LVAR_INT':local[a[0]]=local[a[1]]
                if name=='ADD_INT_LVAR_TO_INT_LVAR':local[a[0]]+=local[a[1]]
            if not 2238<=pc<=5003:continue
            if name=='IS_NUMBER_GREATER_THAN_INT_LVAR' and a[1]=='@33':start=a[0]
            if name=='SET_FIXED_CAMERA_POSITION':eye=a[:3]*2
            if name=='CAMERA_SET_VECTOR_MOVE':eye=a[:6]
            if name in ('POINT_CAMERA_AT_POINT','CAMERA_SET_VECTOR_TRACK'):
                target=a[:3]*2 if len(a)<6 else a[:6]
                self.shots.append((start,a[6] if len(a)>6 else 1,np.array([eye,target]).reshape(2,2,3)))
        self.subtitle=[(local['@'+str(i+68)],local['@'+str(i+43)],local['@'+str(95+2*i)]) for i in range(24)]
        b=read('data/paths/carrec.img');paths={}
        for i,j,h,k in struct.iter_unpack('<IHH24s',b[8:8+32*struct.unpack_from('<I',b,4)[0]]):
            if text(k) not in ('carrec706.rrr','carrec707.rrr'):continue
            rows=struct.iter_unpack('<I6x6b4x3f',b[i*2048:(i+(h or j))*2048])
            paths[text(k)]=np.array([r for r in rows if r[7]])
        p,q=paths['carrec706.rrr'],paths['carrec707.rrr']
        q[:,0]+=p[-1,0]+13000
        self.path=np.vstack((p,q));self.length=self.path[-1,0]/1000
        self.scenery()
        blob=world['copcarla.dff'];gs=geometries(blob)
        mats=[];nodes=[]
        for local,parent,name,_ in frames(blob):
            mats.append(mats[parent]@local if parent>=0 else local);nodes.append(name)
        for _,atom in chunks(sub(blob,16),20):
            frame,j=struct.unpack_from('<ii',sub(atom,1))
            if nodes[frame].endswith(('_dam','_vlo')):continue
            g=gs[j];v=geometry(g)[0]
            for k in ([i for i,n in enumerate(nodes) if n.startswith('wheel_')] if nodes[frame]=='wheel' else [frame]):
                points=v@mats[k][:3,:3].T+mats[k][:3,3]
                def transform(dst,src=points):dst[:]=src@self.orientation+self.position
                self.add(g,{**txd('vehicle'),**txd('copcarla')},transform,dynamic=True)
        self.atlas=np.array(list(self.bitmaps.values()),'u1')
    def camera(self,t):
        ms=t*1000
        row=np.array([np.interp(ms,self.path[:,0],col) for col in self.path.T])
        a=row[1:4]/126;b=row[4:7]/126
        self.orientation=np.array([a,b,np.cross(a,b)])
        self.position=row[7:]-self.origin
        start,duration,shot=next(s for s in reversed(self.shots) if s[0]<=ms)
        eye,target=shot[:,0]+(shot[:,1]-shot[:,0])*min(1,(ms-start)/duration)
        eye-=self.origin;target-=self.origin
        f=target-eye;f/=np.linalg.norm(f)
        r=np.cross(f,[0,0,1]);r/=np.linalg.norm(r)
        return np.array([r,np.cross(f,r),f,eye],'f4'),110

english='bonus/localizations/original files [eng]/'
def strings(prefix=''):
    b=read(prefix+'text/american.gxt');size=struct.unpack_from('<I',b,8)[0];g={}
    for k,p in struct.iter_unpack('<8sI',b[12:12+size//12*12]):
        if b[p:p+4]!=b'TKEY':p+=8
        if b[p:p+4]!=b'TKEY':continue
        sz=struct.unpack_from('<I',b,p+4)[0];t=b[p+16+sz:]
        g.update({h:t[o:o+500].partition(b'\0')[0] for o,h in struct.iter_unpack('<II',b[p+8:p+8+sz])})
    return g
gxt=[strings(),strings(english)]
fonts=[dict(textures(read(p+'models/fonts.txd')))['font1'].getchannel('A') for p in ('',english)]
def caption(key,lang=0):
    line=gxt[lang][zlib.crc32(key.strip().upper().encode())^0xffffffff].replace(b'~z~',b'').replace(b'~n~',b' ')
    font=fonts[lang];scale=2 if lang else 1
    words=[]
    for word in line.split():
        glyphs=[]
        for ch in word:
            x=(ch-32)%16*64;y=(ch-32)//16*80
            glyph=font.crop((x//scale,y//scale,(x+64)//scale,(y+80)//scale))
            r=glyph.point(lambda a:255 if a>112 else 0).getbbox()
            if not r:continue
            glyph=glyph.crop((r[0],0,r[2],80//scale))
            glyphs.append(glyph.resize((max(2,round(glyph.width*.149*scale)),14),Image.Resampling.LANCZOS))
        words.append((sum(x.width+1 for x in glyphs),glyphs))
    width=228
    while True:
        rows=[[]];length=[0]
        for w,gs in words:
            if length[-1]+w>width:rows.append([]);length.append(0)
            rows[-1].append(gs);length[-1]+=w+4
        if len(rows)<=3:break
        width+=8
    mask=Image.new('L',(width+4,42))
    for j,row in enumerate(rows):
        x=(mask.width-length[j]+2)//2
        for word in row:
            for im in word:
                mask.paste(im,(x,(3-len(rows)+j)*14));x+=im.width+1
            x+=4
    a=np.asarray(mask.resize((240,42),Image.Resampling.LANCZOS))
    if lang:a=np.minimum(255,a.astype('i4')*255//221).astype('u1')
    return ((a[:,::2]&240)|(a[:,1::2]>>4)).tobytes().ljust(5120,b'\0')

def dialogue():
    import scm
    banks=list(struct.iter_unpack('<B3xII',read('audio/config/banklkup.dat')))
    script=read('audio/sfx/script')
    # Event IDs / PRINT_NOW keys read from INTRO1, INTRO2 and SWEET1.
    groups=[[(20014,'INT1_AP')],[(20200,'INT2_AA')],[(20221,'INT2_EA')],
            [(37416,'SWE1_AR'),(37444,'SWE1_CA'),(37445,'SWE1_CB')],[(37417,'SWE1_AS')],
            [(37420,'SWE1_AV')],[(37423,'SWE1_BA'),(37427,'SWE1_BE')],[(37430,'SWE1_BH'),(38607,'SWEX_AH')]]
    for mission,start,end in [(11,628,774),(11,774,854),(11,314,570),(12,110,498),
                              (12,498,600),(12,600,768),(12,768,848),(13,115,249),(13,249,431),
                              (14,175,367),(14,381,549),(14,563,611),(14,625,769),(14,783,831),
                              (14,845,893),(14,907,955),(14,969,1063),
                              (15,175,463),(15,477,765),(15,779,995),(15,1009,1201),(15,1215,1431),
                              (15,1445,1565),(15,1579,1675),(15,1689,1809),
                              (16,110,326),(16,340,676),(16,690,858),(16,872,1092)]:
        instructions=[(name,args[-1]) for pc,_,name,args in scm.listing(mission) if start<=pc<end and args]
        keys=[key for name,key in instructions if name=='SET_VAR_TEXT_LABEL']
        ids=[event for name,event in instructions if name.endswith('_INT_TO_CONSTANT')]
        assert len(keys)==len(ids)>0
        groups.append(list(zip(ids,keys)))
        if ids[0]==20226:groups[-1].append((20232,'INT2_HA'))
    groups.extend([[(37472,'SWE1_YH')],[(37474,'SWE1_YK')],[(37491,'SWE1_ZC')],
                   [(4001,'BALLA_2'),(4000,'BALLA_1'),(34223,'RYDX_BC')]])
    groups.extend([[(37600,'SWE2_AA')],[(37811,'SWE3_BC')],[(37831,'SWE3_DC')],
                   [(37829,'SWE3_DA')],[(37835,'SWE3_DG')],[(37871,'SWE3_JA'),(37872,'SWE3_JB')],
                   [(43200+i,'VO_A'+chr(65+i)) for i in range(5)]])
    seq=list(scm.listing(17))
    keys=[a[1] for pc,_,name,a in seq if name=='SET_LVAR_TEXT_LABEL' and pc<7000]
    ids=[a[1] for pc,_,name,a in seq if name=='SET_LVAR_INT_TO_CONSTANT' and pc<7100]
    assert len(keys)==len(ids)==61
    for group in dict.fromkeys(k[5] for k in keys):
        lines=[(i,k) for i,k in zip(ids,keys) if k[5]==group]
        if group in 'ABGHK':groups.append(lines)
        else:groups.extend([[v] for v in lines])
    seq=list(scm.listing(18))
    keys=[a[1] for pc,_,name,a in seq if name=='SET_LVAR_TEXT_LABEL' and 13487<=pc<=14121]
    ids=[a[1] for pc,_,name,a in seq if name=='SET_LVAR_INT_TO_CONSTANT' and 13501<=pc<=14135]
    assert len(keys)==len(ids)==28
    lines=list(zip(ids,keys))
    groups.extend([[lines[-1]]+lines[:7],lines[7:9],lines[9:11],[lines[11]],lines[12:22],lines[22:27]])
    for m in (19,27,28):
        seq=list(scm.listing(m))
        keys=[a[1] for pc,_,name,a in seq if name in ('SET_VAR_TEXT_LABEL','SET_LVAR_TEXT_LABEL')]
        ids=[a[1] for pc,_,name,a in seq if name in ('SET_VAR_INT_TO_CONSTANT','SET_LVAR_INT_TO_CONSTANT') and a[1]>3000]
        assert len(keys)==len(ids)
        sequences=('LOWR_K','SMO1_A','SMO1_B','SMO1_C','SMO1_E','SMO1_G','SMO1_H','SMO1_J','SMO1_K','SMO2_B')
        for event,key in dict.fromkeys(zip(ids,keys)):
            if key=='SMOX_AF':continue # no corresponding GXT entry
            last,prev=groups[-1][-1]
            if event!=last+1 or key[:6]!=prev[:6] or key[:6] not in sequences or event==22836:
                groups.append([])
            groups[-1].append((event,key))
    with (out/'speech.bin').open('wb') as f:
        f.write(bytes(8192));index=[]
        for event,key,left in [(e,k,len(group)-j) for group in groups for j,(e,k) in enumerate(group)]:
            typ,off,size=banks[137+event//200]
            i=event%200;count=struct.unpack_from('<I',script,off)[0]
            assert typ==3 and i<count
            start,_,hz=struct.unpack_from('<IIH',script,off+4+i*12)
            end=struct.unpack_from('<I',script,off+16+i*12)[0] if i+1<count else size
            samples=np.frombuffer(script,'<i2',(end-start)//2,off+4804+start)
            wave=resample_poly(samples.astype(float),16000,hz)
            assert wave.std()>100
            pcm=np.clip(wave,-32767,32767).astype('<i2').tobytes()
            index.append(struct.pack('<IIII',event,f.tell(),len(wave),left))
            f.write(caption(key));f.write(caption(key,1));f.write(pcm);f.write(bytes(-len(pcm)%512))
        assert len(index)<=512
        f.seek(0);f.write(b''.join(index))
        print('Mission dialogue:',len(index),'lines',flush=True)

def write_scene(name,scene,wave,reuse=False):
    captions=[(int(t),int(t)+int(d),caption(key)+caption(key,1)) for t,d,key in scene.subtitle]
    n=math.ceil(scene.length/.08)
    assert len(wave)>=n*1280 and np.std(wave)>100
    print(name,'audio',len(wave)/16000,'seconds, RMS',int(np.std(wave)),'captions',len(captions),flush=True)
    path=out/(name+'.bin')
    if reuse:
        source=path.open('rb')
        magic,count=struct.unpack('<4sI',source.read(8))
        assert magic in (b'SAV2',b'SAV3') and count==n
        stride=43008 if magic==b'SAV2' else 48128
    with path.with_suffix('.tmp').open('wb') as f:
        f.write(struct.pack('<4sI',b'SAV3',n).ljust(512,b'\0'))
        for i in range(n):
            mask=next((m for a,b,m in reversed(captions) if a<=i*80<b),b'')
            f.write(wave[i*1280:(i+1)*1280].tobytes())
            f.write(mask.ljust(10240,b'\0'))
            if reuse:
                source.seek(512+(i+1)*stride-35328);f.write(source.read(35328))
            else:f.write(scene.frame(i*.08).tobytes().ljust(35328,b'\0'))
        assert f.tell()==512+n*48128
    if reuse:source.close()
    path.with_suffix('.tmp').replace(path)
def bake(name,reuse=False):
    scene=Scene(name)
    wave=stream_audio(names[name])
    missing=math.ceil(scene.length/.08)*1280-len(wave)
    if 0<missing<8000:wave=np.pad(wave,(0,missing))
    write_scene(name,scene,wave,reuse)
def titles():
    import imageio_ffmpeg
    for source,name in [('logo','logo'),('gtatitles','titles')]:
        path=tmp/(source+'.mpg')
        path.write_bytes(read(english+'movies/'+source+'.mpg'))
        cmd=[imageio_ffmpeg.get_ffmpeg_exe(),'-loglevel','error','-i',str(path)]
        raw=subprocess.check_output(cmd+['-vn','-ar','16000','-ac','1','-f','s16le','-'])
        video=subprocess.check_output(cmd+['-an','-vf','fps=25/2,scale=180:135:flags=lanczos,format=rgb24,pad=240:135:30:0',
                                          '-pix_fmt','rgb565be','-f','rawvideo','-'])
        count=len(video)//64800
        assert count>100 and abs(count-len(raw)/2560)<6
        with (out/(name+'.bin')).open('wb') as f:
            f.write(struct.pack('<4sI',b'SAM1',count).ljust(512,b'\0'))
            for i in range(count):
                f.write(raw[i*2560:(i+1)*2560].ljust(2560,b'\0'))
                f.write(video[i*64800:(i+1)*64800].ljust(65024,b'\0'))
        print(name,count,'frames',flush=True)
if __name__=='__main__':
    if len(sys.argv)==1 or '--dialogue' in sys.argv:dialogue()
    if len(sys.argv)==1 or '--titles' in sys.argv:titles()
    if len(sys.argv)==1 or '--ride' in sys.argv:write_scene('ride',Ride(),stream_audio(184))
    for name in (names if len(sys.argv)==1 or '--remux' in sys.argv else sys.argv[1:]):
        if name in names:bake(name,'--remux' in sys.argv)
