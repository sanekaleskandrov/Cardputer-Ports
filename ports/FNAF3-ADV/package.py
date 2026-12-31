"""Verify the SD banks, package the firmware and produce desktop previews."""
from pathlib import Path
from hashlib import file_digest,sha256
from zipfile import ZipFile,ZIP_DEFLATED
from struct import unpack_from
import json
from PIL import Image

root=Path(__file__).resolve().parent
sd=root/'BinDeck'
dest=sd/'Games/FN3'
save=dest/'state.sav'
assert save.read_bytes()==b''.join(bytes(496)+b'GOLD-FN3-SAVE01'+bytes([i]) for i in range(2))
release=root/'Release'
release.mkdir(exist_ok=True)
base='FNAF3-ADV-0.1.0'
catalog=json.loads((root/'catalog.json').read_text('utf8'))
assert len(catalog['images'])==977 and len(catalog['sounds'])==70
assert len(catalog['routes'])==25 and len(catalog['vents'])==10
for bank,entries in [('art',4096),('audio',512),('subs',1024)]:
    path=dest/(bank+'.bin')
    with path.open('rb') as f:header=f.read(8*entries)
    seen=set();blocks=[]
    for j in range(entries):
        pos,n=unpack_from('<II',header,8*j)
        if not pos:
            assert n==0
            continue
        assert n
        if bank=='art':
            w,h=n&65535,n>>16
            assert 0<w<=312 and 0<h<=135 and j<3200
            n=w*h*2
        if bank=='subs':n*=164
        blocks.append((pos,n));seen.add(j)
    end=len(header)
    for pos,n in sorted(blocks):
        assert end<=pos<end+(512 if bank=='audio' else 1)
        end=pos+n
    assert end==path.stat().st_size
    if bank=='art':
        assert set(map(int,catalog['images']))|{3199}|set(range(1400,1410))|set(range(2000,2054))<=seen
        for i,count in enumerate([41,41,16,21,13,16,14]):
            assert all(1500+i*50+j in seen for j in range(count))
    if bank=='audio':assert set(map(int,catalog['sounds']))==seen
    if bank=='subs':assert seen=={j+i*512 for j in (31,37,33,34,35,36,90,91) for i in (0,1)}
    print(bank,len(seen),end)
fw=sd/'Firmware/FNAF3.bin'
b=fw.read_bytes()
assert b[0]==233 and b[12]==9 and sha256(b[:-32]).digest()==b[-32:]
def digest(p):
    with p.open('rb') as f:return file_digest(f,'sha256').hexdigest()
checks=[]
def package(suffix,items):
    path=release/(base+suffix+'.zip')
    with ZipFile(path,'w',ZIP_DEFLATED,compresslevel=5) as z:
        for p,member in items:z.write(p,member)
    with ZipFile(path) as z:
        assert len(z.namelist())==len(items)
        assert ('Games/FN3/state.sav' in z.namelist())==(suffix=='')
        for p,member in items:
            with z.open(member) as f:assert file_digest(f,'sha256').hexdigest()==digest(p)
    checks.append(digest(path)+'  '+path.name)
    print(path.name,path.stat().st_size,flush=True)
payload=[(p,p.relative_to(sd).as_posix())for p in [fw,dest/'art.bin',dest/'subs.bin',dest/'audio.bin']]
package('',payload+[(save,'Games/FN3/state.sav')])
package('-Update',payload)
kit=root.parent/'GoldDeck'
src=[p for p in root.iterdir()if p.suffix in ('.md','.py','.inc','.cpp','.json')]
src+=[kit/'build.py',root.parent/'SideEffects/lcd.inc',root.parent/'UCN-ADV/source.py',
      root.parent/'UCN-ADV/media.inc',*(kit/'board').glob('*')]
package('-Source',[(p,p.relative_to(root.parent).as_posix())for p in sorted(src)if p.is_file()])
(release/'SHA256SUMS.txt').write_text('\n'.join(checks)+'\n','ascii')
def frame(name):
    with Image.open(root/f'Preview/FN3-{name}.png')as im:
        return im.convert('RGB').resize((480,270),Image.Resampling.NEAREST)
def board(name,items):
    res=Image.new('RGB',(960,270*len(items)//2))
    for i,k in enumerate(items):res.paste(frame(k),(480*(i%2),270*(i//2)))
    res.save(release/(name+'.png'))
board('FNAF3',['title','office','cam9','shaft','repair','follow'])
board('FNAF3-Arcade',['game'+str(k) for k in range(6)])
frames=[frame(f'night{k:03d}')for k in range(136)]
frames[0].save(release/'FNAF3.gif',save_all=True,append_images=frames[1:],duration=80,loop=0,disposal=2)
