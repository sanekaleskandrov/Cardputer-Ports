"""Read only selected Unity records from the supplied fan APK, without running it."""
import io,json,os,struct,sys,tempfile,textwrap,zipfile
from pathlib import Path
import cv2
import numpy as np
from PIL import Image,ImageFilter,ImageDraw
from scipy.signal import resample_poly
import soundfile as sf
sys.path.insert(0,str(Path(os.environ['TEMP'])/'opencode/side-tools'))
import UnityPy,fmod_toolkit

root=Path(__file__).resolve().parent
dest=root/'BinDeck/Games/PGS'
dest.mkdir(parents=True,exist_ok=True)
apk=zipfile.ZipFile(sys.argv[1] if len(sys.argv)>1 else next(Path('D:/Downloads').glob('*/*ukey*.apk')))
prefix='assets/bin/Data/'
files={}
for entry in apk.infolist():
    if not entry.filename.startswith(prefix) or len(entry.filename.split('/')[-1])!=32:continue
    with apk.open(entry) as src:head=src.read(2048)
    if head[8:12]!=b'\0\0\0\x16':continue
    off=struct.unpack_from('>Q',head,32)[0]
    if off+4>len(head):continue
    n=struct.unpack_from('<I',head,off)[0]
    if not 0<n<180:continue
    name=head[off+4:off+4+n].decode('utf8','ignore')
    kind=struct.unpack_from('<I',head,head.index(0,48)+10)[0]
    if kind in (28,49,83):files[name]=entry

def asset(name):
    env=UnityPy.load(apk.read(files[name]))
    return next(iter(env.objects)).read()
def data(name):return json.loads(asset(name).m_Script)
def texture(name):return asset(name).image.convert('RGBA')
def crop(im):return im.crop(im.getbbox())
def resize(im,w,h):return im.resize((w,h),Image.Resampling.LANCZOS)
def fit(im,w,h):
    im=crop(im);im.thumbnail((w,h),Image.Resampling.LANCZOS);return im

def story():
    scripts={s['name']:s for s in data('scripts')['scripts']}
    nodes=[a for name in ('CS_EVENT_000_00','CS_EVENT_000_01') for a in scripts[name]['nodes']]
    lines={a['s']:a['s2'] for a in nodes if a['t']=='Dialogue' and a['s']}
    options=next(a['l'] for a in nodes if a['t']=='WaitChoice')
    assert len(lines)==16 and len(options)==2
    rules=data('rules')
    weak,strong=rules['drinks'][:2]
    keys=sorted(lines)+options+['SYS_NEWGAME_000',weak['name'],strong['name']]
    assert keys[12:14]==['EVE_000_120','EVE_000_130']
    raw=bytearray([rules['players'][0]['alcoholMax'],*rules['levels'][0]['famMax'],
                   weak['alcohol'],strong['alcohol']])
    for row in rules['patterns']:raw.extend([row['weight'],row['strong']])
    assert len(raw)==14 and sum(raw[6::2])==100
    tricks=rules['tricks'][:3]
    assert rules['players'][0]['handLimit']==2
    for drink in (weak,strong):
        assert [c['trick'] for c in drink['cards']]==[1,2,3]
        assert sum(c['weight'] for c in drink['cards'])==100
        raw.extend(c['weight'] for c in drink['cards'])
    raw.extend([-tricks[2]['param'][0],-tricks[2]['extra'][0]])
    keys.extend(card['name'] for card in tricks)
    for lang in ['ru','en']:
        strings=data('text_'+lang)
        loc=dict(zip(strings['k'],strings['v']))
        for key in keys:
            s=loc[key].upper().replace('Ё','Е').replace('—','-').replace('…','...')
            s=' '.join(s.split())
            text='\n'.join(textwrap.wrap(s,36))
            buf=bytes(128+ord(c)-1040 if 'А'<=c<='Я' else ord(c) if ord(c)<128 else 32 for c in text)
            assert len(buf)<192 and text.count('\n')<5,(key,text)
            raw.extend(buf.ljust(192,b'\0'))
    (dest/'story.bin').write_bytes(raw)
    return [lines[k] for k in keys[:16]]

def encode(im):
    a=np.asarray(im.convert('RGBA'),dtype=np.uint16)
    c=(a[:,:,0]>>3)<<11|(a[:,:,1]>>2)<<5|(a[:,:,2]>>3)
    return np.where(a[:,:,3]<100,0,np.maximum(c,1)).astype('>u2').tobytes()

def bar():
    y,x=np.mgrid[:135,:240]
    glow=np.exp(-((x-120)**2/6500+(y-69)**2/2300))
    wood=np.asarray(resize(texture('t_woodwall01_c'),240,135).convert('RGB'))
    bg=Image.fromarray(np.uint8(wood*.33+[19,2,20]+glow[:,:,None]*[158,29,81]))
    shelves=fit(texture('t_centerlowbottle_front01'),96,80)
    draw=ImageDraw.Draw(bg)
    for i in [0,1]:
        left=i*164-10
        draw.rectangle((left,16,left+96,98),fill='#351531',outline='#682948')
        bg.paste(shelves,(left+1,19),shelves)
        for j in (14,57,98):draw.rectangle((left,j,left+96,j+2),fill='#190e1c')
    return bg.filter(ImageFilter.GaussianBlur(.65))

def images():
    buf=bytearray(512);index=0
    def put(frames,fps=0):
        nonlocal index
        w,h=frames[0].size
        assert all(im.size==(w,h) for im in frames)
        buf.extend(bytes(-len(buf)%512))
        struct.pack_into('<I4H',buf,index*12,len(buf),w,h,len(frames),fps)
        for frame in frames:buf.extend(encode(frame))
        index+=1
    put([bar()])
    put([fit(texture('logo_en'),169,86)])
    for i in (20,40,50,80,100,120):
        im=texture(f't_event_000_{i:03}')
        if i!=120:
            a=np.asarray(im)[:,:,:3]
            row,col=np.where(a.max(2)>32)
            im=im.crop((col.min(),row.min(),col.max()+1,row.max()+1))
            im.thumbnail((238,104),Image.Resampling.LANCZOS)
        else:im=resize(im,240,135)
        put([im])
    for i in (10,20):put([fit(texture('drink'+str(i)),28,68)])
    for i in ('loop','select'):
        put([resize(crop(texture(f't_glass_a_typea_{i}_{j:04}')),20,28) for j in ((1,4,7,10) if i=='loop' else (1,3,5,7,9))],9)
    with tempfile.TemporaryDirectory(dir=Path(os.environ['TEMP'])/'opencode') as tmp:
        for name in ('t_fam_standby_a_typea_02','t_fam_standby_a_typea_03','t_fam_cheers_a_typea','t_fam_drink_a_typea_01','t_event_010_090'):
            file=Path(tmp)/'clip.mp4';file.write_bytes(apk.read('assets/mov/'+name+'.mp4'))
            video=cv2.VideoCapture(str(file));frames=[]
            assert video.get(cv2.CAP_PROP_FPS)==24
            while True:
                ok,a=video.read()
                if not ok:break
                if name.startswith('t_fam'):
                    a=cv2.resize(a[:,384:1536],(128,120),interpolation=cv2.INTER_AREA)
                    b,g,r=cv2.split(a)
                    mask=g.astype(int)>np.maximum(b,r)+25
                    a[mask]=0
                    frame=Image.fromarray(np.dstack((a[:,:,::-1],np.uint8(~mask)*255)))
                else:frame=Image.fromarray(cv2.resize(a,(218,99),interpolation=cv2.INTER_AREA)[:,:,::-1])
                frames.append(frame)
                video.grab()
            video.release()
            put(frames,12)
    for i in range(1,4):put([fit(texture(f'card{i}_0'),32,56)])
    assert index==20
    (dest/'art.bin').write_bytes(buf)
    print('graphics',index,len(buf))

def audio(voices):
    out=bytearray(512)
    effects=['clickbutton','bgm010','bgm070','bgm150_2','bgm020-1','bgm020-2','bgm020-4',
             'trick_lighter','trick_twohand','trick_icepick','putglass','selectglass']
    for i,name in enumerate(voices+effects):
        sound=asset(name);r=sound.m_Resource
        src=apk.read(prefix+r.m_Source)[r.m_Offset:r.m_Offset+r.m_Size]
        wav=next(iter(fmod_toolkit.raw_to_wav(src,name,sound.m_Channels,sound.m_Frequency).values()))
        a,hz=sf.read(io.BytesIO(wav),always_2d=True)
        samples=resample_poly(a.mean(1),8000,hz)
        peak=max(abs(samples));assert peak>.0001
        pcm=np.clip(samples*119/peak,-127,127).astype('i1').tobytes()
        out+=bytes(-len(out)%512)
        struct.pack_into('<II',out,i*8,len(out),len(pcm));out+=pcm
    (dest/'audio.bin').write_bytes(out)
    print('audio',len(out))

if __name__=='__main__':
    # The legacy 0.1 writer used the same filename with a different layout.
    from stage import build
    build()
