"""Repack graphics and raw sound resources from the supplied 0.3.0 APK."""
from pathlib import Path
from zipfile import ZipFile
from elftools.elf.elffile import ELFFile
from PIL import Image,ImageDraw,ImageEnhance
from scipy.signal import resample_poly
import numpy as np
import io,struct,sys,hashlib

root=Path(__file__).resolve().parent
out=root/'BinDeck/Games/MC'
out.mkdir(parents=True,exist_ok=True)
apk=Path(sys.argv[1]) if len(sys.argv)>1 else next(Path('D:/Downloads').glob('*/minecraft-pe-0-3-0.apk'))
z=ZipFile(apk)
lib=z.read('lib/armeabi-v7a/libminecraftpe.so')
assert b'v0.3.0' in lib
print('APK',hashlib.sha256(apk.read_bytes()).hexdigest())
def image(name):return Image.open(io.BytesIO(z.read('assets/'+name+'.png'))).convert('RGBA')
terrain=image('terrain');items=image('gui/items')
def tile(source,k):
    x=k%16*16;y=k//16*16
    return source.crop((x,y,x+16,y+16))

# Block order is shared with game.cpp. Top, side, bottom.
blocks=[(0,0,0),(0,3,2),2,1,16,(21,20,21),53,18,205,17,34,33,50,12,13,
        4,49,(43,59,4),(62,44,62),80,7,(4,35,4),36,37,48,64,67,66,19,32,22,23,24,
        (9,8,10),105,(102,119,102),(21,116,21),(21,117,21),(69,70,71),130,144,161,146,162,
        194,178,54,224,237,73,5,51,160,103]
tools=[53,55,23,7,96,97,98,99,64,65,66,67,112,113,114,115,10,87,88,41,21,5]
assert len(blocks)==54 and len(tools)==22
textures=[];faces=[]
indices=[]
def texture(k):
    if k not in indices:
        indices.append(k);im=tile(terrain,k)
        if k==0:
            a=np.asarray(im).copy()
            a[:,:,:3]=(a[:,:,:3].astype('f')*[.57,.87,.31]).clip(0,255)
            im=Image.fromarray(a)
        if k==3:
            a=np.asarray(im).copy()
            v=a[:,:,:3].astype('f')
            m=(v[:,:,1]>v[:,:,0]) | ((abs(v[:,:,0]-v[:,:,2])<7)&(np.arange(16)[:,None]<5))
            a[:,:,:3][m]=(v[m]*[.72,1.04,.52]).clip(0,255)
            im=Image.fromarray(a)
        if k==53:
            a=np.asarray(im).copy();a[a[:,:,3]<100]=[38,88,22,255]
            a[:,:,:3]=(a[:,:,:3].astype('f')*[1.12,.78,.70]).clip(0,255);im=Image.fromarray(a)
        if k==205:
            a=np.asarray(im).copy()
            a[:,:,:3]=(a[:,:,:3].astype('f')*[.66,.86,.92]+[14,34,13]).clip(0,255);a[:,:,3]=255
            im=Image.fromarray(a)
        textures.append(im)
    return indices.index(k)
for b in blocks:
    faces.append([texture(k) for k in (b if isinstance(b,tuple) else [b]*3)])
cracks=len(textures)
textures.extend(tile(terrain,k) for k in range(240,250))
def cube(f):
    im=Image.new('RGBA',(16,16));a=[np.asarray(textures[i]) for i in f]
    for j in range(16):
        for i in range(16):
            x=i-7.5;y=j+.5
            if abs(x)>7.51:continue
            if 0<=y-abs(x)*.5<8-abs(x):
                u=int((y+x*.5)*2);v=int((y-x*.5)*2);k=0;light=1
            elif 0<=y-8+abs(x)*.5<8:
                u=int((x%8)*2);v=int((y-8+abs(x)*.5)*2);k=1;light=.83 if x<0 else .65
            else:continue
            r,g,b,alpha=map(int,a[k][v%16,u%16]);im.putpixel((i,j),(int(r*light),int(g*light),int(b*light),alpha))
    return im
icons=[textures[f[1]] if i in (13,14,19,49) else cube(f) for i,f in enumerate(faces)]
icons.extend(tile(items,k) for k in tools)
# Use the hand-authored isometric inventory sprites where present in this APK.
atlas=image('gui/gui_blocks')
def crop(img,x,y,w,h,dw,dh):
    return img.crop((x,y,x+w,y+h)).resize((dw,dh),Image.Resampling.NEAREST)
for block,index in {4:10,5:11,37:12,15:13,20:14,2:15,7:22,28:17,3:18,25:55,
                    16:36,6:37,31:38,30:39,32:40,23:41,21:42,13:44,14:43,49:48,
                    17:54,19:6,33:84,11:95,29:96,39:24,40:32,41:31,42:25,43:26,44:69,45:27}.items():
    icon=crop(atlas,index%10*48,index//10*48,48,48,16,16)
    if icon.getbbox():icons[block]=icon
skins=[image('mob/'+s) for s in ('pig','cow','sheep','chicken','zombie','char')]
skins[2].alpha_composite(image('mob/sheep_fur'))
# The old chicken leg is a one-sided strip on the back of a transparent
# cube. Reuse its texels on a thin solid shin and a separate foot.
bird=skins[3]
for y in range(5):
    for x in range(4):bird.putpixel((40+x,y+1),bird.getpixel((36,3+y)))
for y in range(4):
    for x in range(12):bird.putpixel((40+x,8+y),bird.getpixel((33,1)))
gui=image('gui/gui');heart=image('gui/icons')
widgets=[gui.crop((1,1,21,21)),gui.crop((0,22,24,46)),heart.crop((16,0,25,9)),
         heart.crop((52,0,61,9)),heart.crop((61,0,70,9)),image('gui/background')]
hud=[image('gui/button_pause').resize((12,12),Image.Resampling.NEAREST),heart.crop((16,18,25,27))]
touch=image('gui/touchgui');sprites=image('gui/spritesheet')
widgets.extend([crop(touch,x,144,39,31,18,14) for x in (160,199)])
widgets.extend([crop(touch,0,0,66,26,33,13),crop(touch,66,0,66,26,33,13)])
# Replace the APK's unrelated advertising banner with a small relief using
# its actual title lettering and bitmap font. No screenshot pixels are used.
title=image('gui/title')
face=title.crop((0,0,title.width,int(title.height*.52))).resize((96,13),Image.Resampling.LANCZOS)
logo=Image.new('RGBA',(98,25))
for j in range(5,-1,-1):
    shade=ImageEnhance.Brightness(face).enhance(.03 if j==5 else .32 if j else 1.07)
    logo.alpha_composite(shade.resize((96-j*2,13)),(1+j,j))
draw=ImageDraw.Draw(logo)
draw.polygon([(21,14),(77,14),(75,24),(23,24)],fill='#373135',outline='black')
draw.rectangle((19,13,78,20),fill='#d5c9c4',outline='black')
# Hint the subtitle at the actual display resolution. Scaling a large typeface
# down to this height closes the counters of nearly every letter.
tiny={'P':[6,5,6,4,4],'O':[7,5,5,5,7],'C':[7,4,4,4,7],'K':[5,5,6,5,5],
      'E':[7,4,6,4,7],'T':[7,2,2,2,2],'D':[6,5,5,5,6],'I':[7,2,2,2,7],
      'N':[5,7,7,7,5],' ':[0]*5}
for i,letter in enumerate('POCKET EDITION'):
    for y,row in enumerate(tiny[letter]):
        for x in range(3):
            if row&(4>>x):draw.point((21+i*4+x,y+14),fill='black')
menu=[logo]+[crop(touch,0,y,75,75,56,56) for y in (176,101,26)]
# At 240px the phone's title captions need narrower glyphs than the UI font.
caption={'J':(4,[7,2,2,2,10,4]),'o':(4,[0,0,6,9,9,6]),'i':(1,[1,0,1,1,1,1]),
         'n':(4,[0,0,14,9,9,9]),' ':(2,[0]*6),'G':(4,[7,8,8,11,9,7]),
         'a':(4,[0,0,14,1,15,15]),'m':(5,[0,0,26,21,21,21]),'e':(4,[0,0,6,15,8,7]),
         'S':(4,[7,8,6,1,1,14]),'t':(3,[0,2,7,2,2,1]),'r':(3,[0,0,5,6,4,4]),
         'O':(4,[6,9,9,9,9,6]),'p':(4,[0,0,14,9,14,8,8]),'s':(4,[0,0,7,12,3,14])}
for sheet,label in zip(menu[1:],('Join Game','Start Game','Options')):
    x=(57-sum(caption[c][0]+1 for c in label))//2
    for c in label:
        width,rows=caption[c]
        for dy in (1,0):
            for j,row in enumerate(rows):
                for i in range(width):
                    if row&(1<<(width-i-1)):sheet.putpixel((x+i+dy,8+j+dy),(51,48,48,255) if dy else (242,239,235,255))
        x+=width+1
menu.extend(crop(sprites,x,y,32,32,24,24) for x,y in [(0,64),(0,96),(32,64),(32,96)])
menu.extend([crop(sprites,60,0,18,18,14,14),crop(image('gui/default_world'),0,16,128,96,28,21)])
all_images=textures+icons+skins+widgets+hud+menu
raw=np.concatenate([np.asarray(i).reshape(-1,4) for i in all_images])
palette=Image.fromarray(raw[None,:,:3]).quantize(255,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE)
colors=np.array(palette.getpalette(),dtype='u2').reshape(-1,3)
rgb=np.zeros(256,'<u2')
rgb[1:1+min(len(colors),255)]=((colors[:255,0]>>3)<<11)|((colors[:255,1]>>2)<<5)|(colors[:255,2]>>3)
pixels=np.where(raw[:,3]>78,np.asarray(palette).ravel()+1,0).astype('u1')
font=np.asarray(image('font/default'))[:,:,3].reshape(16,8,16,8).transpose(0,2,1,3).reshape(256,8,8)
data=rgb.tobytes()+np.asarray(faces,'u1').tobytes()+np.packbits(font[:128]>90,axis=2,bitorder='little').tobytes()+pixels.tobytes()
menuSize=sum(im.width*im.height for im in menu)
(out/'ART.BIN').write_bytes(data)
elf=ELFFile(io.BytesIO(lib));sounds={}
for sym in elf.get_section_by_name('.dynsym').iter_symbols():
    if not sym.name.startswith('PCM_'):continue
    section=elf.get_section(sym['st_shndx']);p=sym['st_value']-section['sh_addr']+section['sh_offset']
    channels,width,rate,n=struct.unpack_from('<4I',lib,p)
    assert width==2 and channels in (1,2) and n*channels*width+16==sym['st_size']
    wave=np.frombuffer(lib,'<i2',n*channels,p+16).reshape(-1,channels).mean(axis=1,dtype='f4')
    wave=resample_poly(wave,16000,rate)
    sounds[sym.name[4:]]=np.clip(wave*116/max(2400,np.max(abs(wave))),-127,127).astype('i1').tobytes()
keys=sorted(sounds)
with (out/'SOUND.PCM').open('wb') as f:
    f.write(bytes(512));clips=[]
    for key in keys:
        pcm=sounds[key];clips.append((f.tell(),len(pcm)));f.write(pcm);f.write(bytes(-f.tell()%512))
    f.seek(0)
    for c in clips:f.write(struct.pack('<II',*c))
(root/'resources.h').write_text(f'constexpr int artSize={len(data)-menuSize}, menuSize={menuSize}, texCount={len(textures)}, cracks={cracks}, soundCount={len(keys)};\n'+
    'enum Sound { '+', '.join('s_'+k for k in keys)+' };\n')
for slot in range(3):
    path=out/f'WORLD{slot+1}.SAV'
    if not path.exists():
        path.write_bytes(b''.join(b'MCPE030!'+bytes([slot,bank])+bytes(33*512-10) for bank in range(2)))
print(len(textures),'textures',len(icons),'icons',len(data),'bytes, sounds',len(sounds))
