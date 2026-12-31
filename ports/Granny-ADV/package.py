from pathlib import Path
from zipfile import ZipFile,ZIP_DEFLATED
from hashlib import sha256,file_digest
from struct import unpack_from
from PIL import Image
import sys,re

root=Path(__file__).resolve().parent
sd=root/'BinDeck'
dest=sd/'Games/GRN'
save=dest/'state.sav'
blank=b''.join(bytes(496)+b'GOLD-GRN-SAVE01'+bytes([i]) for i in range(2))
if '--init-save' in sys.argv:
    dest.mkdir(exist_ok=True,parents=True)
    if not save.exists():save.open('xb').write(blank)
    sys.exit()
assert save.read_bytes()==blank
release=root/'Release'
release.mkdir(exist_ok=True)
base='Granny-ADV-0.1.1'
def bank(name,count,indexsize=8192):
    p=dest/(name+'.bin')
    with p.open('rb') as f:
        index=f.read(indexsize);end=indexsize
        for i in range(count):
            pos,size=unpack_from('<II',index,i*8)
            assert pos>=end and size>0,(name,i)
            f.seek(pos);b=f.read(size);assert len(b)==size
            yield b
            end=pos+size
        assert end==p.stat().st_size
for name,n in [('world',745),('views',75)]:
    for data in bank(name,n):
        size=4
        count=unpack_from('<I',data)[0]
        assert 0<count<=2350 and len(data)<=164000
        for i in range(count):
            w,h,d=unpack_from('BBB',data,size+18)
            assert w*h and (d<=46 or 80<=d<=88)
            size+=22+(((w+1)*h-w*(h-1)//2+1)&~1)
        assert size==len(data)
for data in bank('models',373):
    v,f=unpack_from('<II',data,32)
    assert 44+v*10+f*6==len(data)
for data in bank('textures',720):assert len(data)==64836
for data in bank('motion',221):assert unpack_from('<H',data,32)[0]>0
ui={k:int(v)for k,v in re.findall(r'ui(\w+)=(\d+);',(root/'ui.inc').read_text())}
for i,data in enumerate(bank('art',ui['Count'])):
    assert len(data)<=64800
    if i==ui['Gun']:assert len(data)==28+11*unpack_from('<I',data)[0]
    elif ui['Blood']<=i<ui['Item']:assert len(data)==32400
    elif i<9 or ui['Title']<=i<ui['Slot'] or ui['Setup']<=i<ui['Level'] or ui['Info']<=i<ui['Days']:
        assert len(data)==64800
    else:
        w,h=unpack_from('<HH',data)
        assert w<=240 and h<=135 and len(data)==4+2*w*h
for data in bank('audio',64,512):assert len(data)>100
flags=[]
for data in bank('exhibit',594):
    stride,n=unpack_from('<II',data)
    assert stride<=32768 and len(data)==stride*n+8
    flags.append(n>0)
assert sum(flags[:221])==186 and all(flags[221:])
for j,data in enumerate(bank('cuts',221)):
    n=unpack_from('<I',data)[0]
    assert bool(n)!=flags[j] and len(data)==8+n*(24 if j>=215 else 28)
    if n and j<215:assert all(0<=unpack_from('<f',data,32+k*28)[0]<75 for k in range(n))
assert (dest/'nav.bin').stat().st_size==25122
skin=(dest/'skin.bin').read_bytes()
assert len(skin)==4+unpack_from('<I',skin)[0]*6+4*(512+112*112)
firmware=sd/'Firmware/GRANNY.bin'
fw=firmware.read_bytes()
assert fw[0]==233 and fw[12]==9 and sha256(fw[:-32]).digest()==fw[-32:]
def digest(path):
    with path.open('rb') as f:return file_digest(f,'sha256').hexdigest()
manifest=[]
def package(suffix,items):
    path=release/(base+suffix+'.zip')
    with ZipFile(path,'w',ZIP_DEFLATED,compresslevel=3)as z:
        for p,member in items:z.write(p,member)
    with ZipFile(path) as z:
        assert len(z.namelist())==len(items)
        assert ('Games/GRN/state.sav' in z.namelist())==(suffix=='')
        for p,member in items:
            with z.open(member) as f:assert file_digest(f,'sha256').hexdigest()==digest(p)
    manifest.append(digest(path)+'  '+path.name)
    print(path.name,path.stat().st_size,flush=True)
banks='actors art audio cuts exhibit models motion nav skin textures views world'.split()
game=[(p,p.relative_to(sd).as_posix())for p in [firmware]+[dest/(k+'.bin')for k in banks]]
game.append((root/'README.md','Granny-ADV/README.md'))
package('',game+[(save,'Games/GRN/state.sav')])
patch=[pair for pair in game if pair[0] in (firmware,dest/'art.bin')]
previous=release/'Granny-ADV-0.1.0.zip'
if previous.exists():
    with ZipFile(previous) as old:
        for p,member in game:
            if p.suffix=='.bin' and (p,member) not in patch:
                with old.open(member) as f:assert file_digest(f,'sha256').hexdigest()==digest(p),member
package('-Update',patch)
kit=root.parent/'GoldDeck'
source=[p for p in root.iterdir()if p.suffix in ('.md','.py','.inc','.cpp','.json')]
source.extend([kit/'build.py',root.parent/'SideEffects/lcd.inc',*(kit/'board').glob('*')])
package('-Source',[(p,p.relative_to(root.parent).as_posix())for p in sorted(source)if p.is_file()])
checks=release/'SHA256SUMS.txt'
prior=[s for s in checks.read_text('ascii').splitlines() if base not in s] if checks.exists() else []
checks.write_text('\n'.join(prior+manifest)+'\n','ascii')
def pic(name,w=480):
    with Image.open(root/f'Preview/GRN-{name}.png')as im:
        return im.convert('RGB').resize((w,w*9//16),Image.Resampling.NEAREST)
sheet=Image.new('RGB',(960,810))
for i,label in enumerate(['menu','options','pause','day','standing','floor']):
    sheet.paste(pic(label),(480*(i%2),270*(i//2)))
sheet.save(release/(base+'.png'))
seq=[('standing',900),('crouch',850),('standing',600),('prethrow',550)]
seq+=[(f'fall{i:02}',70) for i in range(25)]+[('floor',1500)]
frames=[pic(s)for s,t in seq]
frames[0].save(release/(base+'-Drop.gif'),save_all=True,append_images=frames[1:],duration=[t for s,t in seq],loop=0,disposal=2)
