"""Verify the install images and archive only the files used by TER."""
from pathlib import Path
from hashlib import file_digest,sha256
from zipfile import ZipFile,ZIP_DEFLATED
from struct import unpack_from,pack
from PIL import Image
import json

root=Path(__file__).resolve().parent
sd=root/'BinDeck'
dest=sd/'Games/TER'
release=root/'Release'
release.mkdir(exist_ok=True)
stem='Terraria-ADV-0.2.0'
catalog=json.loads((root/'catalog.json').read_text('utf8'))
art=(dest/'art.bin').read_bytes()
audio=(dest/'audio.bin').read_bytes()
world=(dest/'world.bin').read_bytes()
fw=sd/'Firmware/TERRARIA.bin'
b=fw.read_bytes()
assert b[0]==233 and b[12]==9 and sha256(b[:-32]).digest()==b[-32:]
assert len(catalog['items'])==125 and len(catalog['images'])==669
end=0
for i,(off,w,h) in enumerate(catalog['images']):
    assert 2*off==end and w and h
    if i<len(catalog['images'])-158:
        n=unpack_from('<H',art,end)[0]
        start=end+2+2*n
        pixels=art[start:start+(w*h+1)//2]
        assert 1<=n<=16 and all(max(v&15,v>>4)<n for v in pixels)
        end=start+2*((w*h+3)//4)
    elif i>=len(catalog['images'])-20:end+=512+w*h
    else:end+=w*h*2
assert end==len(art)
end=512
for i in range(len(catalog['music'])+len(catalog['sounds'])):
    off,size=unpack_from('<II',audio,8*i)
    assert size and off==end+(-end%512)
    end=off+size
assert end==len(audio)
library=(dest/'items.bin').read_bytes()
assert unpack_from('<4sHHH',library)==(b'LIB3',6195,3591,696)
for i in range(1,6196):
    p=512*i
    assert unpack_from('<H',library,p)[0]==i and library[p+32] and library[p+96] and any(library[p+160:p+448])
for i in range(3591):
    p=6196*512+64*i
    station,bench,count,liquid=unpack_from('<hHHH',library,p)
    assert -1<=station<754 and bench<=6195 and 1<=count<=12 and liquid<=2
    for j in range(count+1):
        key,n=unpack_from('<HH',library,p+8+4*j)
        assert 1<=key<=6195 and 1<=n<=9999
base=((6196*512+3591*64+511)//512+6195)*512
gear=base+696*1024
assert len(library)>gear and (len(library)-gear)%936==0
for i in range(1,6196):
    p=512*i
    index=unpack_from('<H',library,p+450)[0]
    if index:assert gear+936*(index-1+[0,1,3,12][library[p+21]])<=len(library)
assert all(library[base+i*1024] and library[base+i*1024+64] for i in range(696))
assert world[:16]==pack('<4s6H',b'TER2',4200,1200,2099,224,28,16)
assert len(world)==5040512+174*52
assert max(v&63 for v in world[512:5040512])<len(catalog['tiles'])
for k in range(174):
    p=5040512+52*k
    x,y=unpack_from('<HH',world,p)
    assert world[512+(y//16*150+x//28)*448+y%16*28+x%28]&63==catalog['tiles'].index('Chest')
    assert all(v<=6195 for v in unpack_from('<24H',world,p+4)[::2])
saves=[dest/f'world{i}.sav' for i in [1,2,3]]
for i,path in enumerate(saves):
    with path.open('rb') as f:
        for j in range(22532):assert f.read(512)==pack('<4sHH',b'TER1',i,j)+bytes(504)
        assert not f.read(1)
def digest(path):
    with path.open('rb') as f:return file_digest(f,'sha256').hexdigest()
checks=[]
def package(suffix,files,base=sd):
    path=release/(stem+suffix+'.zip')
    with ZipFile(path,'w',ZIP_DEFLATED,compresslevel=6) as z:
        for p in files:z.write(p,p.relative_to(base).as_posix())
    with ZipFile(path) as z:
        assert len(z.namelist())==len(files)
        assert sum(n.endswith('.sav') for n in z.namelist())==(0 if suffix else 3)
        for p in files:
            with z.open(p.relative_to(base).as_posix()) as f:assert file_digest(f,'sha256').hexdigest()==digest(p)
    checks.append(digest(path)+'  '+path.name)
    print(path.name,path.stat().st_size)
payload=[fw,dest/'art.bin',dest/'audio.bin',dest/'world.bin',dest/'items.bin']
package('',payload+saves)
package('-Update',payload)
kit=root.parent/'GoldDeck'
src=[p for p in root.iterdir() if p.suffix in ('.md','.py','.inc','.cpp','.json')]
src+=[root/'legacy.dat',kit/'build.py',root.parent/'SideEffects/lcd.inc',*(kit/'board').glob('*')]
package('-Source',sorted(p for p in src if p.is_file()),root.parent)
(release/(stem+'-SHA256SUMS.txt')).write_text('\n'.join(checks)+'\n','ascii')
(release/(stem+'-README.md')).write_bytes((root/'README.md').read_bytes())
def frame(name):
    with Image.open(root/f'Preview/TER-{name}.png') as im:
        return im.convert('RGB').resize((480,270),Image.Resampling.NEAREST)
board=Image.new('RGB',(960,540))
for i,k in enumerate(['zenith','recipe','pillar','moon']):board.paste(frame(k),(480*(i%2),270*(i//2)))
board.save(release/(stem+'.png'))
frames=[frame(f'walk{i:03d}') for i in range(91)]+[frame(f'battle{i:03d}') for i in range(55)]
frames.extend(frame(k)for k in ['zenith','recipe','bestiary','latejournal','pillar','moon'])
frames.extend(frame(f'lunar{i:03d}')for i in range(60))
frames.append(frame('ending'))
frames[0].save(release/(stem+'.gif'),save_all=True,append_images=frames[1:],duration=[80]*91+[100]*55+[1500]*6+[150]*60+[1800],loop=0,disposal=2)
