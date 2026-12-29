"""Bake selected stock Godot meshes to small shaded RGB565 sprites on the PC."""
import os
import struct
import subprocess
import sys
import wave
from functools import lru_cache
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw
from scipy.signal import resample_poly
from scipy.spatial.transform import Rotation
from pack import Pack, default

root = Path(__file__).resolve().parent
tmp = Path(os.environ["TEMP"]) / "opencode"
work = tmp / 'br-adv-assets'
work.mkdir(exist_ok=True)
dest = root / 'BinDeck/Games/BR'
dest.mkdir(parents=True, exist_ok=True)
game = Path(os.environ.get("BR_EXE", default))
pack = Pack(game)


def extract():
    exe = tmp / 'br-43/Godot_v4.3-stable_win64_console.exe'
    with (work/'converter.log').open('wb') as log:
        subprocess.run([exe, '--headless', '--quit', '--script', 'convert.gd', '--', game, work],
                       cwd=root, check=True, stderr=log, timeout=60)


@lru_cache(None)
def texture(text):
    data = pack.read(next(x for x in pack.entries if x.endswith('.ctex') and text in x))
    w, h, levels, fmt = struct.unpack_from('<HHII', data, 40)
    if fmt not in (17,19):
        raise ValueError(f'Unsupported texture format {fmt}')
    return Image.frombytes('RGBA', (w,h), data[52:], 'bcn', (fmt-16, 'DXT1' if fmt==17 else 'DXT5')).convert('RGB')


@lru_cache(None)
def mesh(name):
    parts = []
    with (work/(name+'.mesh')).open('rb') as f:
        while raw := f.read(4):
            mat = f.read(int.from_bytes(raw,'little')).decode()
            n, m = struct.unpack('<II',f.read(8))
            def floats(w):
                return np.frombuffer(f.read(n*w*4),'<f4').reshape(n,w)
            vertices, normals, uv = floats(3), floats(3), floats(2)
            ix = np.frombuffer(f.read(m*4),'<i4').reshape(-1,3)
            if 'grabber' not in mat and mat != 'void':
                parts.append((mat, vertices, normals, uv, ix))
    return parts


def material(name, mat):
    if mat == 'skin': return ('dealer head rigged1_skin' if name=='face' else 'dealer head crushed test1_skin')
    if 'hand_left' in mat: return 'dealer hands on table1_skin'
    if 'wood' in mat: return 'shotgun main1_wood'
    if 'metal' in mat: return 'shotgun main1_metal24 pump action painted.png'
    if 'felt' in mat: return 'backroom blockout6_tabletop felt shotgun radius with lines greyed out'
    return {'Material.001':[219,196,156], 'Material':[12,7,5], 'brass':[252,173,63],
            'shell blank':[62,142,232], 'shell cap':[147,165,182]}.get(mat,[88,76,71])


def render(name, size, angle=0, tilt=0):
    # Orthographic depth buffer with interpolated normals, UVs and hard top light.
    w,h = np.array(size)*2
    rgb = np.zeros((h,w,4),np.uint8)
    depth = np.full((h,w),-np.inf)
    parts = mesh(name)
    points = np.vstack([v for _,v,_,_,_ in parts])
    center = (points.max(0)+points.min(0))/2
    base = -90 if name in ('face','hurt','hands','table') else 0
    rotation = Rotation.from_euler('yx',[base+angle,tilt],degrees=True).as_matrix().T
    view = (points-center)@rotation
    scale = min((w-3)/np.ptp(view[:,0]),(h-3)/np.ptp(view[:,1]))
    if name in ('face','hurt'): scale = min(w,h)*.465
    for mat,v,n,uv,ix in parts:
        q = (v-center)@rotation
        q[:,:2] = q[:,:2]*[scale,-scale]+[w/2,h/2]
        norm = n@rotation
        color = material(name,mat)
        tex = np.asarray(texture(color)) if isinstance(color,str) else None
        for start in range(0,len(ix),128):
            indices = ix[start:start+128]
            pts = q[indices]
            low = np.maximum(0,np.ceil(pts[:,:,:2].min(1)).astype(int))
            high = np.minimum([w,h],1+np.floor(pts[:,:,:2].max(1)).astype(int))
            counts = np.maximum(high-low,0)
            areas = counts.prod(1)
            ids = np.repeat(np.arange(len(pts)),areas)
            if not len(ids): continue
            k = np.arange(len(ids))-(np.cumsum(areas)-areas)[ids]
            x = low[ids,0]+k%counts[ids,0]
            y = low[ids,1]+k//counts[ids,0]
            a,b,c = pts[ids,:,:2].transpose(1,2,0)
            u,vv = b-a,c-a
            dx,dy = x-a[0],y-a[1]
            with np.errstate(divide='ignore',invalid='ignore'):
                det = u[0]*vv[1]-u[1]*vv[0]
                s,t = (dx*vv[1]-dy*vv[0])/det,(dy*u[0]-dx*u[1])/det
                valid = (s>=0)&(t>=0)&(s+t<=1)&(abs(det)>1e-8)
            if not valid.any(): continue
            x,y,ids,s,t = (a[valid] for a in (x,y,ids,s,t))
            weights = np.stack((1-s-t,s,t),axis=1)
            z = (weights*pts[ids,:,2]).sum(1)
            np.maximum.at(depth,(y,x),z)
            keep = depth[y,x]==z
            x,y,ids,weights = (a[keep] for a in (x,y,ids,weights))
            def interpolate(src):
                return np.einsum('ij,ijk->ik',weights,src[indices[ids]])
            normal = interpolate(norm)
            if tex is not None:
                uvp = (interpolate(uv)%1*[tex.shape[1],tex.shape[0]]).astype(int)
                base_color = tex[uvp[:,1],uvp[:,0]]
            else: base_color = np.array(color)
            light = np.maximum(0,normal@[-.35,.8,.41])
            rim = np.maximum(0,normal@[.85,.3,-.25])
            spec = np.maximum(0,normal@[-.25,.51,.82])**14
            if name in ('face','hurt','hands'):
                col = base_color*(.048+light[:,None]*.96)*[1,.76,.61]+rim[:,None]*[52,13,5]+spec[:,None]*34
            else:
                col = base_color*(.36+light[:,None]*1.3)+rim[:,None]*[48,20,7]+spec[:,None]*105
            rgb[y,x,:3] = np.clip(col,0,255)
            rgb[y,x,3] = 255
    return Image.fromarray(rgb).resize(size,Image.Resampling.LANCZOS)


def background():
    room = texture('backroom blockout6_brick').resize((240,130)).crop((0,0,240,135))
    speaker = texture('speaker1 edited').resize((54,60))
    draw = ImageDraw.Draw(room)
    for x in [9,177]:
        draw.rectangle((x-3,0,x+56,74),fill='#181914',outline='#695644',width=2)
        room.paste(speaker,(x,3))
    for x in [73,165]:
        draw.line((x,0,x,75),'#604b42',3)
        draw.line((x,0,x,75),'#302521')
    for x in [68,172]:
        draw.rectangle((x-2,10,x+1,36),'#e76636')
        draw.line((x,10,x,36),'#ffd8a4')
    room.paste((19,15,12),(0,62,240,135))
    table = render('table',(300,72),0,29)
    room.paste(table,(-30,60),table)
    hands = render('hands',(141,42),0,18)
    room.paste(hands,(49,40),hands)
    y,x = np.mgrid[:135,:240]
    light = np.clip(.85-((x-120)/135)**2*.67-((y-53)/115)**2,.1,1)
    light[y<62] *= .55
    pixels = np.array(room)*light[:,:,None]*[1.13,.91,.77]
    pixels += np.random.default_rng(12).normal(0,1.8,(135,240,1))
    return Image.fromarray(np.uint8(pixels.clip(0,255))).convert('RGBA')


def encode(im):
    r,g,b,a = np.asarray(im,dtype=np.uint16).transpose(2,0,1)
    color = (r>>3)<<11 | (g>>2)<<5 | (b>>3)
    return np.where(a<95,0,np.maximum(color,1)).astype('>u2').tobytes()


def sound(name,n):
    with wave.open(str(work/(name+'.wav'))) as wav:
        samples = np.frombuffer(wav.readframes(wav.getnframes()),'<i2').reshape(-1,wav.getnchannels()).mean(1)
        samples = resample_poly(samples,16000,wav.getframerate())[:n]
    samples[-100:] *= np.linspace(1,0,100)
    samples *= 86/max(abs(samples))
    return np.pad(samples.astype('i1'),(0,n-len(samples))).tobytes()


def bake():
    bg = background()
    faces = [render(name,(72,70),a,4) for name in ['face','hurt'] for a in [-9,0,9]]
    guns = [render('gun',(148,42),a,-9) for a in [0,42,68,82,-82]]
    shell = render('shell',(9,19),0,10)
    raw = b'BR01'+bytes(sum(pack.rounds(),[]))
    raw += b''.join(map(encode,[bg,*faces,*guns,shell]))
    raw += sound('temp gunshot_live',22000)+sound('temp gunshot_blank',2400)+sound('health counter beep2',2000)
    (dest/'TABLE.BIN').write_bytes(raw)
    print('TABLE.BIN',len(raw))
    for img,xy in [(faces[1],(84,0)),(guns[0],(46,66)),(shell,(27,78))]:
        bg.paste(img,xy,img)
    bg.resize((960,540),Image.Resampling.NEAREST).save(work/'table.png')


if __name__ == '__main__':
    if '--rebake' not in sys.argv: extract()
    bake()
