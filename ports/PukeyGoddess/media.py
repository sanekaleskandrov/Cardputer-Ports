"""Convert the supplied Android media into sector-aligned, seekable SD banks."""
from bake import *
import re
from functools import lru_cache

movies=sorted(Path(f).stem for f in apk.namelist() if f.endswith('.mp4'))
ui='btn_off btn_on heading panel frame coinbar key_silver key_gold key_goddess coin coin_back doll publisher logo_en cardback next xp_on boardline'.split()
sizes=[(130,14),(130,14),(214,19),(230,128),(220,114),(60,14)]+[(20,20)]*5+[(52,55),(138,42),(108,62),(32,56),(9,6),(72,4),(228,6)]
stills=sorted(n for n in files if n.startswith(('t_event_','t_ending_','t_specialart_','t_key_i_')))
cards=[f'card{i}_{j}' for i in range(1,11) for j in range(4)]
drinks=[f'drink{i*10}' for i in range(1,13)]
ghosts=sorted({f['t'] for a in data('scene')['ghosts'] for f in a['frames']})
pics=ui+cards+drinks+stills+ghosts
names=pics+['movie_'+n for n in movies]
sounds=sorted(n for n,e in files.items() if e.file_size<1024 and next(iter(UnityPy.load(apk.read(e)).objects)).type.name=='AudioClip')
def norm(n):return re.sub('[^a-zA-Z0-9_]','_',n)
def header(f,group,keys):
    f.write('namespace '+group+' {\n')
    for i,k in enumerate(keys):f.write(f'constexpr int {norm(k)}={i};\n')
    f.write(f'constexpr int Count={len(keys)};\n}}\n')

def picture(n):
    im=texture(n)
    if n in ui:return resize(crop(im),*sizes[ui.index(n)])
    if n in cards:return resize(crop(im),32,56)
    if n in drinks:return fit(im,30,61)
    if n in ghosts:return fit(im,33,40)
    if n.startswith('t_event_'):
        y,x=np.where(np.asarray(im)[:,:,:3].max(2)>32)
        if len(y):im=im.crop((x.min(),y.min(),x.max()+1,y.max()+1))
    im.thumbnail((240,135),Image.Resampling.LANCZOS)
    return im

def movie(n,tmp):
    path=tmp/'in.mp4';path.write_bytes(apk.read('assets/mov/'+n+'.mp4'))
    v=cv2.VideoCapture(str(path))
    src=v.get(cv2.CAP_PROP_FPS);assert src>0,n
    step=max(1,round(src/12));fps=round(src/step)
    fam=n.startswith(('t_fam_','fb_da_')) and 'cutin' not in n
    i=0
    while v.grab():
        i+=1
        if (i-1)%step:continue
        ok,a=v.retrieve();assert ok
        h,w=a.shape[:2]
        if fam:a=a[:,w//5:w-w//5];w=a.shape[1]
        scale=min(240/w,135/h)
        rgb=cv2.resize(a,(round(w*scale),round(h*scale)),interpolation=cv2.INTER_AREA)
        keyed=fam or n.startswith('t_player_') or 'cutin' in n
        if keyed:
            # Widen before comparing: white or pink highlights otherwise wrap
            # at 255 and disappear together with the green screen.
            b,g,r=cv2.split(rgb.astype('i2'))
            excess=g-np.maximum(b,r)
            mask=excess>24
            g=np.minimum(g,np.maximum(b,r)+3)
            rgb=np.uint8(np.clip(cv2.merge((b,g,r))*1.07,0,255))
        b,g,r=cv2.split(rgb)
        c=((r.astype('u2')>>3)<<11)|((g.astype('u2')>>2)<<5)|(b>>3)
        c[c==0]=1
        if keyed:c[mask]=0
        yield c.shape[1],c.shape[0],fps,c.astype('>u2').tobytes()
    v.release()

def gallery():
    path=dest/'gallery.new'
    with tempfile.TemporaryDirectory(dir=dest.resolve().parent) as tmp, path.open('wb') as out:
        index=bytearray(12*len(names));out.write(index)
        for i,n in enumerate(names):
            out.write(bytes(-out.tell()%512));pos=out.tell();count=0
            if n.startswith('movie_'):
                for w,h,fps,b in movie(n[6:],Path(tmp)):out.write(b);count+=1
            else:
                im=picture(n);w,h=im.size;count=1;fps=0;out.write(encode(im))
            assert count and out.tell()==pos+count*w*h*2,n
            struct.pack_into('<I4H',index,12*i,pos,w,h,count,fps)
        print(len(names),'media',out.tell());out.seek(0);out.write(index)
    path.replace(dest/'gallery.bin')

def mix():
    with (dest/'mix.bin').open('wb') as out:
        index=bytearray(8*len(sounds));out.write(index)
        for i,n in enumerate(sounds):
            obj=asset(n);r=obj.m_Resource
            b=apk.read(prefix+r.m_Source)[r.m_Offset:r.m_Offset+r.m_Size]
            wav=next(iter(fmod_toolkit.raw_to_wav(b,n,obj.m_Channels,obj.m_Frequency).values()))
            a,hz=sf.read(io.BytesIO(wav),always_2d=True)
            a=resample_poly(a.mean(1),8000,hz)
            pcm=np.clip(a*114/max(.02,max(abs(a))),-127,127).astype('i1').tobytes()
            out.write(bytes(-out.tell()%512))
            struct.pack_into('<II',index,i*8,out.tell(),len(pcm));out.write(pcm)
        print(len(sounds),'clips',out.tell());out.seek(0);out.write(index)

if __name__=='__main__':
    with (root/'media.inc').open('w',encoding='utf8') as f:
        header(f,'Img',names);header(f,'Snd',sounds)
    gallery()
    mix()
