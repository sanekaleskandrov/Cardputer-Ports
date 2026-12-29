"""Bake Unity MeshFilter geometry, UV0, material transforms and sprites into SD pages."""
from scene import *
from unity import base,root
import re,ctypes,subprocess,zlib,lz4.block

@functools.lru_cache(maxsize=1)
def rasterizer():
    dll=work/'raster.dll'
    subprocess.run([base/'cru-zig/ziglang/zig.exe','cc','-shared','-O3',root/'tools/raster.c','-o',dll],cwd=work,check=True)
    render=ctypes.CDLL(str(dll)).bake
    P,I,F=ctypes.c_void_p,ctypes.c_int,ctypes.c_float
    render.argtypes=[P,P,P,I,I,I,F,P,I,P,I,I,F]
    render.restype=None
    return render

def srcID(path):return int(re.search(r'\d+',path)[0])

@functools.lru_cache(maxsize=50)
def material(k,index):
    f=art(k)[0]
    m=f.objects[index]
    name=m.peek_name()
    props=m.read_typetree()['m_SavedProperties']
    env=dict(props['m_TexEnvs'])['_MainTex']
    ref=env['m_Texture']
    if ref['m_FileID']:f=art(srcID(f.externals[ref['m_FileID']-1].path))[0]
    tex=f.objects[ref['m_PathID']]
    im=tex.read().image.convert('RGBA')
    color=dict(props['m_Colors'])['_Color']
    light=sum(color[v] for v in 'rgb')/3
    if name.startswith('road'):
        im=im.resize((64,96),Image.Resampling.LANCZOS)
    elif 'Grass' in name or name.startswith('side'):
        im=im.resize((48,16),Image.Resampling.LANCZOS)
    else:im.thumbnail((384,384),Image.Resampling.LANCZOS)
    scale=np.array(list(env['m_Scale'].values()))
    if tex.peek_name() in ('GrassLine1Black','GrassLine2'):
        # Clamp the alpha cutout in V; repeating would leave a floating strip of grass.
        scale[1]=1.
    return (np.ascontiguousarray(im),scale,
            np.array(list(env['m_Offset'].values())),light,tex.peek_name())

def meshes(s):
    from UnityPy.helpers.MeshHelper import MeshHandler
    geom={}
    for o in s.db.values():
        if o.type.name!='MeshRenderer':continue
        d=o.read_typetree()
        if not d['m_Enabled']:continue
        j=d['m_GameObject']['m_PathID']
        p=s.path[j]
        batch=d['m_StaticBatchInfo']
        parts=[s.db[u['component']['m_PathID']] for u in s.db[j].read_typetree()['m_Component']]
        r=next(u for u in parts if u.type.name=='MeshFilter').read_typetree()['m_Mesh']
        key=r['m_FileID'],r['m_PathID']
        if key not in geom:
            db=s.db if not key[0] else art(srcID(s.ext[key[0]]))[0].objects
            mesh=MeshHandler(db[key[1]].read());mesh.process()
            geom[key]=np.array(mesh.m_Vertices),np.array(mesh.m_UV0),mesh.get_triangles()
        xyz,uv,tri=geom[key]
        for n,m in enumerate(d['m_Materials']):
            src=srcID(s.ext[m['m_FileID']])
            tex,scale,offset,light,name=material(src,m['m_PathID'])
            indices=np.asarray(tri[batch['firstSubMesh']+n])
            pos=xyz[indices]
            if not batch['subMeshCount']:
                pos=pos@s.mat[j][:3,:3].T+s.mat[j][:3,3]
            vs=np.concatenate((pos,uv[indices]*scale+offset),axis=2)
            yield p.startswith('Meshes'),name,tex,vs,light

def sprites(s):
    for j,path in s.path.items():
        if re.match('LapTime|Line|SpritesDist|Roads|Bridges',path):continue
        ref=s.sprite(j)
        if not ref:continue
        source,i,d=ref
        im,px,py,unit=spr(i,srcID(source))
        uv=np.array([(0,0),(1,0),(1,1),(0,1)])
        xy=(uv*(im.width,im.height)-(px,im.height-py))/unit
        if d['m_FlipX']:xy[:,0]*=-1
        if d['m_FlipY']:xy[:,1]*=-1
        m=s.mat[j]
        pos=xy@m[:3,:2].T+m[:3,3]
        # Upright distant trees share the camera angle but recede into the background.
        if not path.startswith('Meshes'):
            pos[:,1]=pos[:,1].min()+(pos[:,1]-pos[:,1].min())*.72
            pos[:,0]=pos[:,0].mean()+(pos[:,0]-pos[:,0].mean())*.72
        vs=np.column_stack([pos,uv])[[[0,1,2],[0,2,3]]]
        pic=im.copy();pic.thumbnail((160,160),Image.Resampling.LANCZOS)
        yield path.startswith('Meshes'),'sprite',np.ascontiguousarray(pic),vs,1.

def bake(s,ground,k):
    # One page is 12.8 world units. Include 25.6 units before and after the course.
    W=(math.ceil((len(ground)-1)/25.6)+4)*128
    H=128
    origin=np.interp((np.arange(W)+.5-256)*.2,np.arange(len(ground)),ground).astype('f')
    pixels=np.zeros((W,H),'<u4')
    depth=np.full((W,H),1000,dtype='f')
    draw=rasterizer()
    materials=collections.Counter()
    optional=[]
    def blit(tex,vs,light):
        vs=vs.astype('f',order='C')
        vs[:,:,0]+=25.6
        vs[:,:,1]+=vs[:,:,2]*.195
        draw(pixels.ctypes.data,depth.ctypes.data,origin.ctypes.data,W,H,88,10,
             vs.ctypes.data,len(vs),tex.ctypes.data,tex.shape[1],tex.shape[0],light)
    for source in (meshes(s),sprites(s)):
        for obstacle,name,tex,vs,light in source:
            materials[name]+=1
            if obstacle:optional.append((tex,vs,light))
            else:blit(tex,vs,light)
    clean=pixels.copy()
    for args in optional:blit(*args)
    def rgba(a):return a.view('u1').reshape(W,H,4)
    sample=rgba(pixels)[::8].copy()
    sample=Image.fromarray(sample).convert('RGB')
    palette=sample.quantize(127,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE)
    colors=np.array(palette.getpalette(),dtype=np.uint16).reshape((-1,3))
    pal=np.zeros(256,dtype='<u2')
    pal[1:1+len(colors)]=(colors[:,0]>>3)*2048+(colors[:,1]>>2)*32+(colors[:,2]>>3)
    def quantize(a):
        im=Image.fromarray(rgba(a)).convert('RGB').quantize(palette=palette,dither=Image.Dither.NONE)
        return np.where(a,np.asarray(im)+1,0).astype('u1').reshape(-1,H*128)
    indexed=quantize(pixels)
    free=quantize(clean)
    data=bytearray()
    directory=[]
    for normal,plain in zip(indexed,free):
        def append(chunk):
            packed=lz4.block.compress(chunk.tobytes(),mode='high_compression',compression=8,store_size=False)
            assert 0<len(packed)<=16384
            loc=(len(data),len(packed),zlib.crc32(packed))
            data.extend(packed)
            return loc
        a=append(normal)
        b=a if np.array_equal(normal,plain) else append(plain)
        directory.append(struct.pack('<6I',*a,*b))
    (work/f'scene{k}').write_bytes(pal.tobytes())
    (work/f'terrain{k}').write_bytes(data)
    (work/f'tiles{k}').write_bytes(b''.join(directory))
    return dict(materials=materials,tiles=len(directory),compressed=len(data))
