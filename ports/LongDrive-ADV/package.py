"""Verify resource offsets, RAM loader header and installation layout."""
from pathlib import Path
from hashlib import sha256
from zipfile import ZipFile,ZIP_DEFLATED
from struct import unpack_from,iter_unpack
from PIL import Image
import re

root=Path(__file__).resolve().parent
sd=root/'BinDeck'
dest=sd/'Games/TLD'
release=root/'Release'
release.mkdir(exist_ok=True)
stem='LongDrive-ADV-0.2.0'
fw=sd/'Firmware/LONGDRIV.bin'
blob=fw.read_bytes()
assert blob[:2]==b'\xe9\x02' and blob[12]==9 and sha256(blob[:-32]).digest()==blob[-32:]
files=[fw]
index=[]
for name in ['scenes','meshes','textures','motion']:
    p=dest/(name+'.bin');files.append(p);raw=p.read_bytes()
    tag,n,start=unpack_from('<4sII',raw)
    assert tag==b'TLD2' and len(raw)==start+n*48
    end=512;count=0
    for i,(off,size,frames,ms,title)in enumerate(iter_unpack('<IIHH36s',raw[start:])):
        assert off==end and frames and not size%frames
        end=off+size;count+=frames
        index.append(f'{name}\t{i+1}\t{title.rstrip(bytes(1)).decode()}\t{frames}')
    assert end==start
    print(name,n,count)
(release/(stem+'-Index.tsv')).write_text('bank\tid\tname\tframes\n'+'\n'.join(index)+'\n','utf8')
for name in ['cargo','art','audio','rigs','menu']:files.append(dest/(name+'.bin'))
assert (dest/'menu.bin').stat().st_size==28160+600*64800
assert (dest/'rigs.bin').stat().st_size==2560*unpack_from('<I',(dest/'scenes.bin').read_bytes(),4)[0]
resident=int(re.search(r'Resident=(\d+)',(root/'art.inc').read_text())[1])
assert (dest/'art.bin').stat().st_size==resident+64800
assert (dest/'cargo.bin').stat().st_size==4096*len(re.findall(r'\d+', (root/'cargo.inc').read_text().split('{')[1].split('}')[0]))
props=(dest/'cargo.bin').read_bytes()
for off in range(0,len(props),4096):
    nv,nf=unpack_from('<HH',props,off)
    assert nv and nf and 4+nv*6+nf*8<=2048
    points=list(iter_unpack('<hhh',props[off+4:off+4+nv*6]))
    visible=False
    for i,j,k,c in iter_unpack('<HHHH',props[off+4+nv*6:off+4+nv*6+nf*8]):
        a,b,d=points[i],points[j],points[k]
        if not visible:
            visible=any((a[u]-b[u])*(d[v]-b[v])!=(a[v]-b[v])*(d[u]-b[u])
                        for u,v in [(0,1),(1,2),(2,0)])
    assert visible,off
assert all(len(p.stem)<=8 and len(p.suffix)<=4 for p in files)
save=dest/'state.sav'
blank=b''.join(bytes(496)+b'GOLD-TLD-SAVE01'+bytes([i])for i in range(6))
if not save.exists():save.write_bytes(blank)
checks=[]
def package(suffix,items,base,first=False):
    p=release/(stem+suffix+'.zip')
    with ZipFile(p,'w',ZIP_DEFLATED,compresslevel=7)as z:
        for path in sorted(items):z.write(path,path.relative_to(base).as_posix())
        if first:z.writestr('Games/TLD/state.sav',blank)
    with ZipFile(p)as z:
        assert z.testzip() is None
        assert bool([n for n in z.namelist()if n.endswith('.sav')])==first
        if first:assert z.read('Games/TLD/state.sav')==blank
        if base==sd:
            assert all(n=='Firmware/LONGDRIV.bin' or n.startswith('Games/TLD/') for n in z.namelist())
            print(p.name,p.stat().st_size,'installed',sum(i.file_size for i in z.infolist()))
    checks.append(sha256(p.read_bytes()).hexdigest()+'  '+p.name)
package('',files,sd,True)
package('-Update',files,sd)
kit=root.parent/'GoldDeck'
src=[p for p in root.iterdir()if p.suffix in ('.inc','.py','.cpp','.md')]
src+=[kit/'build.py',root.parent/'SideEffects/lcd.inc',*(kit/'board').glob('*')]
package('-Source',src,root.parent)
(release/(stem+'-SHA256SUMS.txt')).write_text('\n'.join(checks)+'\n','ascii')
(release/(stem+'-README.md')).write_bytes((root/'README.md').read_bytes())
def shot(name):
    return Image.open(root/('Preview/TLD-'+name+'.png')).convert('RGB').resize((480,270),Image.Resampling.NEAREST)
def board(suffix,keys):
    panel=Image.new('RGB',(960,540))
    for j,k in enumerate(keys):panel.paste(shot(k),(480*(j%2),270*(j//2)))
    panel.save(release/(stem+suffix+'.png'))
board('',['title','rules','setup','settings'])
board('-Library',['car02','hinges','bus','model10'])
board('-Menu',['bike','desert','sunset','lake'])
board('-Physics',['charge','throw012','pour','crash'])
physics=[shot('ball'),shot('hold')]+[shot(f'throw{i:03}') for i in range(53)]
physics.extend(shot(k) for k in ['loose','pour','can','crash'])
physics[0].save(release/(stem+'-Physics.gif'),save_all=True,append_images=physics[1:],
    duration=[700,750]+[60]*53+[1200]*4,loop=0,disposal=2)
fleet=Image.new('RGB',(6*220,5*124),(21,20,16))
for i in range(27):
    preview=shot(f'model{i:02}').crop((240,82,460,202))
    fleet.paste(preview,(220*(i%6),124*(i//6)))
fleet.save(release/(stem+'-Fleet.png'))
previous=release/'LongDrive-ADV-0.1.0-Library.png'
if previous.exists():
    comparison=Image.new('RGB',(960,540))
    comparison.paste(Image.open(release/'LongDrive-ADV-0.1.0.png').crop((0,0,480,270)),(0,0))
    comparison.paste(shot('title'),(480,0))
    comparison.paste(Image.open(previous).crop((0,0,480,270)),(0,270))
    comparison.paste(shot('assembly'),(480,270))
    comparison.save(release/(stem+'-Compare.png'))
frames=[shot('title'),shot('setup'),shot('spawn')]+[shot(f'trip{j:03}')for j in range(118)]
frames.extend(shot(k)for k in ['station','night','open','cargo','assembly','rabbit'])
frames[0].save(release/(stem+'.gif'),save_all=True,append_images=frames[1:],
    duration=[1400]*3+[80]*118+[1200]*6,loop=0,disposal=2)
