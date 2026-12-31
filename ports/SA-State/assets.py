"""Read the supplied PC ZIP in memory. Do not execute plugins or extract its paths."""
from pathlib import Path
from functools import lru_cache
import zipfile, struct, os
import numpy as np
from PIL import Image

root = Path(__file__).resolve().parent
out = root / 'BinDeck/Games/SA2'
out.mkdir(parents=True,exist_ok=True)
source = os.environ.get('SA_ZIP') or next(Path('D:/Downloads').glob('*/GTA sa mega downgrade.zip'))
archive = zipfile.ZipFile(source)
files = {p.filename.partition('/')[2].lower():p for p in archive.infolist()}
def read(name):
    return archive.read(files[name.lower()])
def text(b):
    return bytes(b).partition(b'\0')[0].decode('latin1').lower()
def img(path):
    data = memoryview(read('models/'+path+'.img'))
    sign,n = struct.unpack_from('<4sI',data)
    assert sign == b'VER2'
    return {text(name):data[2048*b:2048*(b+(alt or sz))] for b,sz,alt,name in
            struct.iter_unpack('<IHH24s',data[8:8+32*n])}
world = img('gta3')
def chunks(data, kind=None):
    at=0
    while at+12<=len(data):
        tag,n,_=struct.unpack_from('<III',data,at)
        if at+12+n>len(data):break
        if kind is None or tag==kind:
            yield tag,data[at+12:at+12+n]
        at+=12+n
def sub(data,kind):
    return next((d for _,d in chunks(data,kind)),b'')
def array(b,fmt,n,off=0):
    return np.frombuffer(b,dtype=fmt,count=n,offset=off)
def textures(blob):
    for _,native in chunks(sub(blob,22),21):
        s=sub(native,1)
        name=text(s[8:40])
        w,h=struct.unpack_from('<HH',s,80)
        if not w or not h:continue
        if bytes(s[76:79])==b'DXT':
            # Pillow's BCn numbers are BC1/2/3, not the DXT1/3/5 suffixes.
            bc={b'DXT1':1,b'DXT3':2,b'DXT5':3}.get(bytes(s[76:80]))
            if not bc:continue
            im=Image.frombytes('RGBA',(w,h),bytes(s[92:]),'bcn',bc)
        elif len(s)>=92+w*h*4:
            im=Image.frombytes('RGBA' if s[76]==21 else 'RGB',(w,h),bytes(s[92:]),'raw','BGRA' if s[76]==21 else 'BGRX').convert('RGBA')
        else:continue
        yield name,im
@lru_cache(40)
def txd(name):
    return dict(textures(world.get(name+'.txd',b'')))

def clothing(player,name):
    images=dict(textures(player[name+'.txd']))
    if name=='vest':
        base=dict(textures(player['player_torso.txd']))['torso']
        images['vest']=Image.alpha_composite(base,images['vest'].resize(base.size))
    return images

def geometry(g):
    d=sub(g,1)
    fl,nf,nv,_=struct.unpack_from('<4I',d)
    off=16
    colors=None
    if fl&8:
        colors=array(d,'u1',4*nv,off).reshape(-1,4)
        off+=4*nv
    layers=((fl>>16)&255) or (2 if fl&128 else int(bool(fl&4)))
    uv=array(d,'<f4',nv*2,off).reshape(-1,2) if layers else np.zeros((nv,2))
    off+=8*nv*layers
    idx=array(d,'<u2',nf*4,off).reshape(-1,4)
    v=array(d,'<f4',nv*3,off+nf*8+24).reshape(-1,3)
    materials=[]
    for _,m in chunks(sub(g,8),7):
        materials.append((text(sub(sub(m,6),2)),list(sub(m,1)[4:7])))
    return v,idx[:,[1,0,3]],uv,idx[:,2],materials,colors
def geometries(blob):
    return [g for _,g in chunks(sub(sub(blob,16),26),15)]
def frames(blob):
    fl=sub(sub(blob,16),14)
    b=sub(fl,1)
    n=struct.unpack_from('<I',b)[0]
    ext=[d for _,d in chunks(fl,3)]
    for i in range(n):
        local=np.eye(4)
        local[:3]=array(b,'<f4',12,4+i*56).reshape(4,3).T
        yield local,struct.unpack_from('<i',b,52+i*56)[0],text(sub(ext[i],0x253f2fe)),sub(ext[i],0x11e)
def records(k,groups):
    enabled=False
    for raw in read(k).decode('latin1').lower().splitlines():
        s=raw.split('#')[0].strip()
        if not s:continue
        if ',' not in s:enabled=s in groups
        elif enabled:yield [f.strip() for f in s.split(',')]
ide={}
maps=[s.strip()[4:].strip().lower().replace('\\','/') for s in read('data/gta.dat').decode('latin1').splitlines() if s.startswith(('IDE ','IPL '))]
for k in ['data/default.ide']+maps:
    if k in files and k.endswith('.ide'):
        for r in records(k,('objs','tobj','anim','cars','peds')):
            if r[0].isdigit():ide[int(r[0])]=r[1:3]
def instances():
    for k in maps:
        if k in files and k.endswith('.ipl'):
            for r in records(k,('inst',)):
                # Area 13 is also visible from outside (Doherty, jail, etc.).
                if len(r)==11 and (int(r[2])&255 in (0,13)) and 'interior/' not in k:
                    yield int(r[0]),np.array([float(x) for x in r[3:10]])
    for k,b in world.items():
        if not k.endswith('.ipl') or b[:4]!=b'bnry':continue
        n,at=struct.unpack_from('<I20xI',b,4)
        for row in struct.iter_unpack('<7f3i',b[at:at+40*n]):
            if row[8]&255 in (0,13):yield row[7],np.array(row[:7])
def rot(q):
    x,y,z,w=q/np.linalg.norm(q)
    return np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],
                     [2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],
                     [2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])
