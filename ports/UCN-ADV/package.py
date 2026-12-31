"""Build verified DeckDuo payloads and an independent source archive."""
from pathlib import Path
from hashlib import file_digest,sha256
from zipfile import ZipFile,ZIP_DEFLATED
from struct import unpack_from
import json,sys

root=Path(__file__).resolve().parent
sd=root/'BinDeck'
dest=sd/'Games/UCN'
save=dest/'state.sav'
blank=b''.join(bytes(496)+b'GOLD-UCN-SAVE01'+bytes([i])for i in range(2))
if '--init-save' in sys.argv:
    dest.mkdir(exist_ok=True,parents=True)
    if not save.exists():save.open('xb').write(blank)
    sys.exit()
assert len(blank)==1024 and save.read_bytes()==blank
release=root/'Release'
release.mkdir(exist_ok=True)
base='UCN-ADV-0.1.0'
catalog=json.loads((root/'catalog.json').read_text('utf8'))
assert len(catalog['images'])==2184 and len(catalog['sounds'])==308 and len(catalog['presets'])==16
assert sum(f['groups']for f in catalog['scenes'])==5419
for bank,entries in [('art',4096),('audio',512),('subs',1024)]:
    path=dest/(bank+'.bin')
    with path.open('rb') as f:header=f.read(8*entries)
    seen=set();blocks=[]
    for j in range(entries):
        pos,n=unpack_from('<II',header,8*j)
        if not pos:assert not n;continue
        if bank=='art':
            w,h=unpack_from('<HH',header,8*j+4)
            assert 0<w<=312 and 0<h<=135 and j<3200
            n=w*h*2
        if bank=='subs':n*=164
        assert n>0
        seen.add(j);blocks.append((pos,n))
    end=len(header)
    for pos,n in sorted(blocks):
        assert end<=pos<end+(512 if bank=='audio' else 1)
        end=pos+n
    assert end==path.stat().st_size
    if bank=='art':assert set(map(int,catalog['images']))|{3051,3199}<=seen
    if bank=='audio':assert set(map(int,catalog['sounds']))==seen
    if bank=='subs':assert {103,225,320,335,512+103,512+225,512+335}<=seen
    print(bank,len(seen),end)
fw=sd/'Firmware/UCN.bin'
b=fw.read_bytes()
assert b[0]==233 and b[12]==9 and sha256(b[:-32]).digest()==b[-32:]
def digest(p):
    with p.open('rb') as f:return file_digest(f,'sha256').hexdigest()
checks=[]
def package(suffix,items):
    path=release/(base+suffix+'.zip')
    with ZipFile(path,'w',ZIP_DEFLATED,compresslevel=3) as z:
        for p,member in items:z.write(p,member)
    with ZipFile(path) as z:
        assert len(z.namelist())==len(items)
        assert ('Games/UCN/state.sav' in z.namelist())==(suffix=='')
        for p,member in items:
            with z.open(member) as f:assert file_digest(f,'sha256').hexdigest()==digest(p)
    checks.append(digest(path)+'  '+path.name)
    print(path.name,path.stat().st_size,flush=True)
payload=[(p,p.relative_to(sd).as_posix())for p in [fw,dest/'art.bin',dest/'subs.bin',dest/'audio.bin']]
package('',payload+[(save,'Games/UCN/state.sav'),(root/'README.md','UCN-ADV/README.md')])
package('-Update',payload)
kit=root.parent/'GoldDeck'
src=[p for p in root.iterdir()if p.suffix in ('.md','.py','.inc','.cpp','.json')]
src+=[kit/'build.py',root.parent/'SideEffects/lcd.inc',*(kit/'board').glob('*')]
package('-Source',[(p,p.relative_to(root.parent).as_posix())for p in sorted(src)if p.is_file()])
(release/'SHA256SUMS.txt').write_text('\n'.join(checks)+'\n','ascii')
from PIL import Image
def frame(name):
    with Image.open(root/f'Preview/UCN-{name}.png')as im:
        return im.convert('RGB').resize((480,270),Image.Resampling.NEAREST)
def board(name,items):
    res=Image.new('RGB',(960,270*len(items)//2))
    for i,k in enumerate(items):res.paste(frame(k),(480*(i%2),270*(i//2)))
    res.save(release/(name+'.png'))
board('UCN',['grid','office','camera','toy','challenges','samurai'])
board('UCN-Menus',['intro','max','profile','options','offices','power','challenges','unlocks'])
board('UCN-Play',['room1','room2','room3','mask','vent','duct','kitchen','shop'])
frames=[frame(n)for n in ['intro','grid','profile','challenges','offices','office','camera','vent','duct','mask','toy','win','chica','samurai']]
frames[0].save(release/'UCN.gif',save_all=True,append_images=frames[1:],duration=1150,loop=0)
frames=[frame(f'night{k:02d}')for k in range(96)]
frames[0].save(release/'UCN-Night.gif',save_all=True,append_images=frames[1:],duration=80,loop=0)
