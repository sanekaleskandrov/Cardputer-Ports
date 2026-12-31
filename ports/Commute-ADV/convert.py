"""Rebuild SD banks from the supplied Does Not Commute Android archive."""
from pathlib import Path
from zipfile import ZipFile
from PIL import Image,ImageDraw,ImageFont,ImageEnhance
from xml.etree import ElementTree as ET
import os, sys, struct, io, re, zlib, hashlib, subprocess
import numpy as np
import cv2

root=Path(__file__).resolve().parent
tmp=Path(os.environ['TEMP'])/'opencode'
work=tmp/'commute-art'
work.mkdir(exist_ok=True)
out=root/'BinDeck/Games/COMMUTE'
out.mkdir(parents=True,exist_ok=True)
apk=Path(sys.argv[1]) if len(sys.argv)>1 else next(Path('D:/Downloads').glob('*/com.mediocre.commute-1500500.apk'))
assert hashlib.sha256(apk.read_bytes()).hexdigest()=='372708d2a34298083f5e98c277e42a32ce1de157cf3c28991c5c1fca8d17bd04'
archive=ZipFile(apk)
def data(name): return archive.read('assets/'+name+'.mp3')
def image(name):
    b=data(name+'.mtx')
    if b[0]==0:return Image.open(io.BytesIO(b[12:])).convert('RGB')
    w,h,l=struct.unpack_from('<III',b,16)
    im=Image.open(io.BytesIO(b[28:28+l])).convert('RGB')
    im.putalpha(Image.frombytes('L',(w,h),zlib.decompress(b[32+l:])))
    return im
def hud(name):return image('hud/'+name+'.png')
def rgb565(im):
    r,g,b=np.asarray(im,dtype=np.uint16).transpose(2,0,1)[:3]
    return (((r>>3)<<11)|((g>>2)<<5)|(b>>3)).astype('<u2').tobytes()
levels=[e.get('name') for e in ET.fromstring(data('game.xml'))]
def parse(n):
    base='levels/'+n
    lv=ET.fromstring(data(base+'.xml'))
    b=zlib.decompress(data(base+'.bin'))
    p=4+12*struct.unpack_from('<I',b)[0]
    p+=4+8*struct.unpack_from('<I',b,p)[0]
    count=struct.unpack_from('<I',b,p)[0];p+=4
    gates={};bonus=[]
    for i in range(count):
        kind,l=struct.unpack_from('<II',b,p);p+=8
        key=b[p:p+l].decode();p+=l
        x,y,z,qx,qy,qz,qw,*size=struct.unpack_from('<10f',b,p);p+=40
        if kind<=3:gates[key]=(x,z,np.arctan2(2*qy*qw,qw*qw-qy*qy))
        elif -40<x<226 and abs(z)<50 and y>-2:
            bonus.append((x,z,int(key or '0'),kind))
    assert p==len(b)
    return lv.findall('car'),gates,bonus,b
def bake():
    exe=work/'bake.exe'
    if not exe.exists() or exe.stat().st_mtime<(root/'bake.cpp').stat().st_mtime:
        (work/'bake.cpp').write_bytes((root/'bake.cpp').read_bytes())
        subprocess.run([tmp/'cru-zig/ziglang/zig.exe','c++','-O3','-std=c++17','bake.cpp','-o',exe],cwd=work,check=True)
    atlas=image('gfx/level.jpg').tobytes()+image('gfx/sprites.png').tobytes()
    sheet=Image.new('RGB',(1120,960))
    for i,n in enumerate(levels):
        cars,gates,bonus,b=parse(n)
        path=work/(n+'.npz')
        if not path.exists() or path.stat().st_mtime<exe.stat().st_mtime:
            (work/'scene.dat').write_bytes(atlas+zlib.decompress(data('levels/'+n+'.mesh'))+b)
            subprocess.run([exe],cwd=work,check=True)
            raw=(work/'scene.rgb').read_bytes();k=960*2240
            pic=np.frombuffer(raw,'u1',k*3).reshape(960,2240,3)
            h=np.frombuffer(raw,'<f4',k,3*k).reshape(960,2240)
            mat=np.frombuffer(raw,'u1',k,7*k).reshape(960,2240)
            floor=np.fromfile(work/'floor.rgb',dtype='u1').reshape(960,2240,3)
            np.savez_compressed(path,pic=cv2.resize(pic,(560,240),interpolation=cv2.INTER_AREA),
                                ground=cv2.resize(floor,(448,192),interpolation=cv2.INTER_AREA),
                                h=h[4::8,4::8],mat=mat[4::8,4::8])
        m=np.load(path)
        print(n,len(cars),len(bonus),np.unique(m['mat'],return_counts=True),flush=True)
        sheet.paste(Image.fromarray(m['pic']),(560*(i%2),240*(i//2)))
    sheet.save(work/'maps.png')
def carSprite(name,paint):
    b=data('cars/'+name+'.ply')
    nv=int(re.search(rb'element vertex (\d+)',b)[1])
    lines=b.split(b'end_header')[1].strip().splitlines()
    v=np.array([list(map(float,x.split())) for x in lines[:nv]])
    faces=[np.fromstring(s.decode(),dtype=int,sep=' ')[1:] for s in lines[nv:] if s.strip()]
    # First-person forward in the car mesh is +Z. The packed sprite faces north.
    xy=v[:,[0,2]]*[1,-1]
    xy-=(xy.max(0)+xy.min(0))/2
    scale=min(3.35,15/np.ptp(xy[:,0]),31/np.ptp(xy[:,1]))
    xy=np.rint((xy*scale+[8,16])*6).astype('int32')
    col=v[:,6:9]
    col[col.min(1)>249]=np.array(paint)*235+19
    light=np.clip(v[:,3:6]@[.26,.32,.13]+.78,.53,1.08)
    colors=np.clip(col*light[:,None],1,255)
    im=np.zeros((192,96,4),np.uint8)
    for f in sorted(faces,key=lambda f:v[f,1].mean()):
        cv2.fillConvexPoly(im,xy[f],(*colors[f].mean(0),255))
    a=cv2.resize(im,(16,32),interpolation=cv2.INTER_AREA)
    a[a[:,:,3]<90]=0
    return rgb565(a)

def soundbank():
    import soundfile as sf
    from scipy.signal import resample_poly
    names=['clickup0','clear','crash0','rewind0','extralife','world-cleared','splash0','cars/broken','cars/turbo']
    for lv in levels:
        for car in parse(lv)[0]:
            p=carinfo(car.get('type'))
            for key in ['engine','horn','ignition']:
                name='cars/'+p[key]
                if name not in names:names.append(name)
    names+=['../music/'+k for k in levels]
    clips=[]
    with (out/'RADIO.PCM').open('wb') as bank:
        for name in names:
            path=name[3:] if name.startswith('../') else 'snd/'+name
            x,sr=sf.read(io.BytesIO(data(path+'.ogg')),dtype='float32',always_2d=True)
            samples=resample_poly(x.mean(1),8000,sr)
            samples=np.clip(samples*119/max(.05,abs(samples).max()),-126,126).astype('int8')
            clips.append((bank.tell(),len(samples)))
            bank.write(samples.tobytes());bank.write(bytes(-bank.tell()%512))
    return names,clips
def carinfo(name):
    # Two car tags have a missing space / duplicate attribute in the archive.
    p=dict(re.findall(r'(\w+)="([^"]*)"',data('cars/'+name+'.xml').decode().split('>')[0]))
    for k in ['horn','ignition']:
        if 'assets/snd/cars/'+p.get(k,'')+'.ogg.mp3' not in archive.namelist():
            p[k]=(p.get(k) or ('truck' if 'truck' in name else 'compact'))+'-'+k
    return p
def ui():
    aa=Image.Resampling.LANCZOS
    top=hud('menu_top').convert('RGB').resize((240,92),aa)
    wood=hud('menu_bottom').convert('RGB').resize((240,72),aa)
    panel=Image.new('RGB',(240,135))
    panel.paste(top);panel.paste(wood,(0,65))
    logo=hud('menu_logo').resize((170,58),aa)
    panel.paste(logo,(35,5),logo)
    radio=hud('menu_glass').resize((222,48),aa)
    panel.paste(radio,(9,71),radio)
    with (out/'DASH.BIN').open('wb') as f:
        f.write(rgb565(panel))
        f.write(rgb565(hud('hud_briefing_background').convert('RGB').resize((240,52),aa)))
        for name in ['armor','traction','turbo']:
            src=hud('hud_powerup_'+name)
            f.write(rgb565(src.convert('RGB').resize((28,25),aa)))
        font=ImageFont.truetype('C:/Windows/Fonts/ARIALNB.TTF',11)
        for i in range(256):
            c=bytes([i]).decode('cp1251','replace')
            tile=Image.new('L',(12,12))
            ImageDraw.Draw(tile).text((0,-1),c,font=font,fill=255)
            f.write(bytes([max(2,round(font.getlength(c)))]))
            pixels=np.asarray(tile).reshape(-1,4).astype('int32')
            f.write((((pixels+42)//85)@[1,4,16,64]).astype('u1').tobytes())
def surface(i,h,mat):
    # 0 asphalt, 1 grass, 2 solid obstacle, 3 water, 4 bridge (also navigable below).
    road=(mat!=0).astype('u1')
    road[(h>2.3)|(mat==5)]=2
    road[(mat==4)|(h<-1.5)]=3
    road[h<-16]=2
    def area(x1,z1,x2,z2,k):road[60+z1:60+z2,48+x1:48+x2]=k
    if i==1:
        area(38,-30,105,-19,0);area(84,-57,90,57,0)
    if i==2:
        area(65,-31,128,-10,4);area(78,20,91,36,4);area(108,20,128,36,4)
        area(31,30,41,53,4)
    if i==3:
        area(24,-6,32,6,0);area(158,-6,168,6,0)
    if i==4:area(42,-55,54,55,0)
    if i==5:area(78,15,96,25,0)
    if i==6:
        area(50,-19,103,-7,4);area(56,7,115,18,4)
    if i==7:
        area(92,-56,105,56,0);area(1,-6,13,6,0);area(75,-8,122,5,0);area(185,-6,201,6,0)
        area(33,32,44,55,0)
    return road
def pack():
    ui()
    names,clips=soundbank()
    stories=dict(re.findall(r'#story(\d+_\d+)#\s*([^\r\n]+)',data('fonts/localize_ru/story.txt').decode('utf-8-sig')))
    offsets=[];carsUsed=set()
    with (out/'ROADS.BIN').open('wb') as bank:
        for i,n in enumerate(levels):
            cars,gates,bonus,_=parse(n)
            m=np.load(work/(n+'.npz'))
            scene=Image.fromarray(m['pic'])
            scene=ImageEnhance.Contrast(scene).enhance(1.09)
            scene=ImageEnhance.Color(scene).enhance(1.23)
            if i==4:
                scene=Image.fromarray((np.asarray(scene)*[.56,.60,.8]).astype('u1'))
            pic=scene.quantize(256,dither=Image.Dither.NONE)
            offsets.append((bank.tell(),len(cars),len(bonus)))
            bank.write(pic.tobytes())
            bank.write(rgb565(np.array(pic.getpalette(),dtype='u1').reshape(1,-1,3)))
            mask=surface(i,m['h'],m['mat'])
            for boat in [False,True]:
                ok=np.isin(mask,[3,4] if boat else [0,1,4]).astype('u1')
                _,islands=cv2.connectedComponents(cv2.erode(ok,np.ones((3,3),'u1')),connectivity=4)
                for car in cars:
                    if ('boat' in car.get('type'))!=boat:continue
                    a,b=[islands[int(gates[car.get(k)][1]+60),int(gates[car.get(k)][0]+48)] for k in ('in','out')]
                    assert a and a==b,(n,car.attrib,a,b)
            bank.write(mask.tobytes())
            assert len(bonus)<=12
            for x,z,index,kind in bonus:
                bank.write(struct.pack('<ffII',x,z,index,kind))
            for j,c in enumerate(cars):
                name=c.get('type');carsUsed.add(name);p=carinfo(name)
                x,z,angle=gates[c.get('in')];gx,gz,_=gates[c.get('out')]
                assert -40<=x<=225 and -40<=gx<=225
                size=list(map(float,p['size'].split()))
                story=' '.join(stories[f'{i}_{j+1}'].replace('\\n',' ').split()).encode('cp1251','replace')
                assert len(story)<240 and len(name)<20
                flags=int(p.get('type')=='boat')+2*int(name.startswith('hover'))
                bank.write(struct.pack('<9f4B20s240s',x,z,np.pi-angle,gx,gz,float(p['speed']),
                           float(p.get('rotspeed',1)),size[0],size[2],flags,
                           *[names.index('cars/'+p[k]) for k in ('engine','horn','ignition')],
                           name.upper().replace('_',' ').encode(),story))
                bank.write(carSprite(name,list(map(float,c.get('color','1 1 1').split()))))
            bank.write(bytes(-bank.tell()%512))
    with (root/'resources.h').open('w',encoding='utf8') as f:
        print('constexpr struct Level {unsigned offset,count,bonus;} levels[]={',file=f)
        for row in offsets:print('    {%d,%d,%d},'%row,file=f)
        print('};\nconstexpr struct Clip {unsigned offset,count;} clips[]={',file=f)
        for row in clips:print('    {%d,%d},'%row,file=f)
        print('};\nconstexpr int musicBase=%d;'% (len(names)-8),file=f)
    if not (out/'TRIPS.SAV').exists():
        (out/'TRIPS.SAV').write_bytes(b''.join(b'DNCADV01'+bytes([b])+bytes(65*512-9) for b in range(2)))
    print(len(carsUsed),'vehicle models,',len(stories),'stories,',len(names),'clips')
if __name__=='__main__':
    bake()
    pack()
