"""Build the SD resource and its matching C++ index from the supplied APK."""
from unity import root,apk,unpack,sys,work,load
from tracks import atlas,texture
from vehicles import art,spr,Image,rider,wheelImages,pipeImages,np
from PIL import ImageFont,ImageDraw,ImageEnhance
import subprocess,struct,io,wave,json,zlib,hashlib,zipfile

if '--reuse' not in sys.argv:
    unpack()
    for k in ('vehicles','dynamics','tracks'):
        subprocess.run([sys.executable,root/f'tools/{k}.py'],check=True)

dest=root/'Firmware'
dest.mkdir(exist_ok=True)
index=root/'main/assets.h'
index.parent.mkdir(exist_ok=True)
raw=bytearray(b'WC169ADV')
header=['// Generated from Wheelie Challenge 1.69, build 94.','struct Asset {unsigned pos,len,crc;};']
def put(b,alignment=4):
    raw.extend(bytes(-len(raw)%alignment))
    start=len(raw)
    raw.extend(b)
    return '{%d,%d,0x%08xu}'%(start,len(b),zlib.crc32(b))
def group(name,assets,align=4):
    header.append('constexpr Asset '+name+'[]={\n    '+',\n    '.join(put(b,align) for b in assets)+'};')

def small(im,w,h):return im.resize((w,h),Image.Resampling.LANCZOS)
def trackMenu(page):
    bg=small(spr('imgMetal2b')[0],150,150)
    im=Image.new('RGBA',(240,135))
    for x in (-30,120):im.paste(bg,(x,-8))
    im=ImageEnhance.Brightness(im).enhance(.94)
    for i in range(8 if page==0 else 6):
        x=32+(i%4)*44;y=9+(i//4)*44
        n=i+page*8
        card=spr('imgTrack'+(str(n-1 if n<=8 else n) if n else '8Test'),1+page)[0]
        im.alpha_composite(small(card,43,43),(x,y))
    arrow=small(spr('btnArrowRight')[0],16,24)
    im.alpha_composite(arrow if not page else arrow.transpose(Image.Transpose.FLIP_LEFT_RIGHT),(217 if not page else 6,49))
    return atlas([im])[0]

def fixedAtlas(name,entries):
    ims=[small(spr(n,k)[0],w,h) for k,n,w,h in entries]
    if name=='hud':
        # A shared indexed palette retains coloured controls in 4 bits per pixel.
        data,coords=atlas(ims,15)
        p=np.frombuffer(data[512:],dtype='u1')
        if len(p)%2:p=np.append(p,np.uint8(0))
        data=data[:32]+(p[::2]+p[1::2]*16).tobytes()
    else:data,coords=atlas(ims)
    group(name,[data])
    header.append('constexpr int '+name+'Bytes='+str(len(data))+';')
    header.append('constexpr Pic '+name+'Pics[]={'+','.join('{%d,%d,%d}'%c for c in coords)+'};')

font=bytes(next(o.read().m_FontData for o in art()[0].objects.values() if o.type.name=='Font'))
def glyphs():
    f=ImageFont.truetype(io.BytesIO(font),40)
    result=[]
    for i in range(32,127):
        im=Image.new('L',(48,48))
        ImageDraw.Draw(im).text((0,36),chr(i),font=f,anchor='ls',fill=255)
        a=np.asarray(small(im,12,12))
        rows=[sum(max(0,min(3,(int(v)-69)//52))<<(2*j) for j,v in enumerate(row)) for row in a]
        result.append('{'+','.join(map(str,[round(f.getlength(chr(i))/4)]+rows))+'}')
    header.append('WC_SLOW constexpr unsigned titan[95][13]={\n'+',\n'.join(result)+'};')
    smallFont=ImageFont.truetype(io.BytesIO(font),32)
    result=[]
    for i in range(32,127):
        im=Image.new('L',(32,36))
        ImageDraw.Draw(im).text((0,28),chr(i),font=smallFont,anchor='ls',fill=255)
        a=np.asarray(small(im,8,9))
        rows=[sum(max(0,min(3,(int(v)-60)//52))<<(2*j) for j,v in enumerate(row)) for row in a]
        result.append('{'+','.join(map(str,[round(smallFont.getlength(chr(i))/4)]+rows))+'}')
    header.append('WC_SLOW constexpr unsigned short mini[95][10]={\n'+',\n'.join(result)+'};')
glyphs()
with zipfile.ZipFile(apk) as z:
    icon=Image.open(io.BytesIO(z.read('res/mipmap-xxxhdpi-v4/app_icon.png'))).convert('RGBA')
    group('splash',[atlas([small(icon,60,60)])[0]])
group('pages',[trackMenu(i) for i in range(2)])
fixedAtlas('garageUI',[(1,'imgMetal2b',128,128),(1,'btnBlueBase',48,17),(1,'btnRedBase',48,17),
                       (1,'btnArrowRight',14,21),(3,'btnHeads1',33,15),(3,'btnHeads2',33,15),(6,'imgMeterRpm',76,76),
                       (1,'btnPart',17,16),(1,'btnPartPressed',17,16),(1,'btnRedBasePressed',40,14),
                       (1,'imgSliderKnob',9,12)])
fixedAtlas('hud',[(7,n,w,h) for n,w,h in [
    ('imgGaugeSpeedKph2',61,61),('imgMeterSpeedMph',61,61),('LogoStart1',12,33),('logoFinish',43,29)]])
group('pipes',pipeImages())
bikeData=[(work/f'bike{n}').read_bytes() for n in range(1,83)]
for data in bikeData:
    assert len(data)>1046 and all(1046+off+w*h<=len(data) for off,x,y,w,h in struct.iter_unpack('<H4B',data[1028:1046]))
header.append('constexpr int bikePixels='+str(max(map(len,bikeData))-1046)+';')
group('bikes',bikeData)
shocks=json.loads((work/'shocks.json').read_text())
assert len(shocks)==82
header.append('constexpr unsigned char shocks[][2][3]={'+','.join(
    '{'+','.join('{%d,%d,%d}'%(round(f),round(d*100),round(angle)) for f,d,angle in pair)+'}' for pair in shocks)+'};')
styles=[rider(i) for i in range(2)]
rects=[];total=0
for label,count in [('leg',5),('shoe',5),('top',7),('head',29),('hat',11)]:
    a=np.stack([np.frombuffer(r[label+str(i)],dtype='u1').reshape(-1,28,28) for r in styles for i in range(count)])
    slices=[]
    for arr in a.transpose(1,0,2,3):
        y,x=np.where(arr.max(axis=0))
        crop=arr[:,y.min():y.max()+1,x.min():x.max()+1].copy()
        h,w=crop.shape[-2:]
        rects.append((total,x.min(),y.min(),w,h))
        total+=w*h
        slices.append(crop.reshape(len(a),-1))
    packed=np.concatenate(slices,axis=1)
    group(label+'s',[r.tobytes() for r in packed])
header.append('constexpr int suitBytes=%d;'%total)
header.append('constexpr Crop cuts[]={'+','.join('{%d,%d,%d,%d,%d}'%c for c in rects)+'};')
wheels=wheelImages()
for label,count in [('tire',20),('rim',14)]:
    group(label+'s',[wheels[label+str(i)] for i in range(count)])
tracks=json.loads((work/'tracks.json').read_text())
for name in ['sky','scene','road','tiles','terrain']:group(name,[(work/(name+str(t['level']))).read_bytes() for t in tracks])
header.append('constexpr int endLine[]={'+','.join(str(round(t['finish']*100)) for t in tracks)+'};')
header.append('constexpr unsigned char surfaces[]={'+','.join(
    str(2 if 'roadWinter1' in t['materials'] else 1 if 'roadTarmac1' in t['materials'] else 0) for t in tracks)+'};')

def convert(clip):
    with wave.open(io.BytesIO(next(iter(clip.samples.values())))) as wav:
        assert wav.getsampwidth()==2
        src=np.frombuffer(wav.readframes(wav.getnframes()),dtype='<i2').reshape(-1,wav.getnchannels()).mean(axis=1)
        rate=wav.getframerate()
    # Box-filter then interpolate. Preserve the supplied soundtrack and pitch.
    src=np.convolve(src,np.full(max(1,round(rate/11025)),1/max(1,round(rate/11025))),mode='same')
    pcm=np.interp(np.arange(0,len(src),rate/11025),np.arange(len(src)),src)
    return np.clip(np.round(pcm/256),-127,127).astype('i1')
def effect(k,n,loop):
    src=convert(next(o.read() for o in load(f'sharedassets{k}.assets',f'sharedassets{k}.resource').objects if o.type.name=='AudioClip' and o.peek_name()==n))
    if loop:
        length=3072
        src=np.resize(src,max(len(src),length+96))
        j=(len(src)-length-96)//2
        body=src[j:j+length].copy()
        blend=np.arange(96)/96
        body[:96]=src[j+length:j+length+96]*(1-blend)+body[:96]*blend
    else:
        body=np.zeros(3072,dtype='i1')
        body[:min(len(src),3072)]=src[:3072]
    return body.tobytes()
group('motors',[effect(6 if i<4 else 7,n,True) for i,n in enumerate(('2stroke_mid1_on','4stroke_on_mid2','sports1_on3','chopper_on3','bicycle_slow_loop'))])
group('sounds',[effect(7,n,loop) for n,loop in [('skidloop1',True),('Ed_Hurt_7',False),('Julie_Hurt_7',False),('freewheel_slow_loop',True)]])
music=load('sharedassets1.assets','sharedassets1.resource')
group('songs',(convert(o.read()).tobytes() for o in music.objects if o.type.name=='AudioClip'),512)
header.append('constexpr unsigned packSize='+str(len(raw))+';')
header.append('constexpr unsigned packCRC=0x%08xu;'%zlib.crc32(raw))
index.write_text('\n'.join(header)+'\n',encoding='utf8')
(dest/'WC169.PAK').write_bytes(raw)
info=dict(apk=apk.name,sha256=hashlib.sha256(apk.read_bytes()).hexdigest(),tracks=tracks,
          bikes=json.loads((work/'vehicles.json').read_text()))
for bike,pair in zip(info['bikes'],shocks):bike['suspension']=pair
(root/'catalog.json').write_text(json.dumps(info,indent=1))
print(len(raw),hashlib.sha256(raw).hexdigest())
