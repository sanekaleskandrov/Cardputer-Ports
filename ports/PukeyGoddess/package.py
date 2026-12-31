from hashlib import sha256,file_digest
from pathlib import Path
from shutil import copy2
from struct import unpack_from
from zipfile import ZipFile,ZIP_DEFLATED
from PIL import Image

root=Path(__file__).resolve().parent
sd=root/'BinDeck'
assets=sd/'Games/PGS'
release=root/'Release'
version='0.3.1'
release.mkdir(exist_ok=True)
art=(assets/'art.bin').read_bytes()
end=512
assert art[504:512]==b'PGS03ART'
for i in range(35):
    offset,w,h,count,fps=unpack_from('<I4H',art,12*i)
    assert offset>=end and offset%512==0 and 0<w<=240 and 0<h<=196
    assert count>0 and (count==1 or fps>0)
    end=offset+2*w*h*count
assert end==len(art)
for file,count,stride in [('gallery.bin',321,12),('mix.bin',866,8)]:
    with (assets/file).open('rb') as f:
        end=count*stride
        index=f.read(end)
        for i in range(count):
            if stride==8:offset,size=unpack_from('<II',index,i*stride)
            else:
                offset,w,h,frames,fps=unpack_from('<I4H',index,i*stride)
                assert 0<w<=240 and 0<h<=135 and (frames==1 or fps>0)
                size=2*w*h*frames
            assert size>0 and offset>=end and offset%512==0
            end=offset+size
        assert end==f.seek(0,2)
world=(assets/'rooms.bin').read_bytes()
assert unpack_from('<I',world)[0]==len(world)-4<=96300
at=4
while at<len(world):
    packed,faces=unpack_from('<HH',world,at)
    n=packed&255
    assert n and faces and packed>>8<=6
    at+=4+n*(8 if packed>>8 else 6)
    for _ in range(faces):
        assert max(world[at:at+3])<n
        at+=5
    at+=at%2
assert at==len(world)
assert (assets/'surface.bin').stat().st_size==(5*48*48+160*120+3*28*20)*2
assert (assets/'words.bin').stat().st_size==1548*384*2
assert (assets/'events.bin').stat().st_size%16==0
save=assets/'state.sav'
assert save.read_bytes()==b''.join(bytes(496)+b'GOLD-PGS-SAVE01'+bytes([i]) for i in range(2))
firmware=sd/'Firmware/PUKEY.bin'
image=firmware.read_bytes()
assert image[0]==233 and image[12]==9 and sha256(image[:-32]).digest()==image[-32:]

def digest(path):
    with path.open('rb') as f:return file_digest(f,'sha256').hexdigest()
manifest=[]
def package(name,entries):
    dest=release/f'PukeyGoddess-{version}-{name}.zip'
    with ZipFile(dest,'w',ZIP_DEFLATED,compresslevel=3) as z:
        for path,member in entries:z.write(path,member)
    with ZipFile(dest) as z:
        assert len(z.namelist())==len(entries)
        assert ('Games/PGS/state.sav' in z.namelist())==(name=='ADV')
        for path,member in entries:
            with z.open(member) as f:assert file_digest(f,'sha256').hexdigest()==digest(path)
    manifest.append(digest(dest)+'  '+dest.name)
    print(dest.name,dest.stat().st_size)

files=[firmware]+[assets/(name+'.bin') for name in ('art','events','gallery','mix','rooms','surface','words')]
base=[(p,p.relative_to(sd).as_posix()) for p in files]+[(root/'README.md','PukeyGoddess/README.md')]
package('Firmware',[(firmware,'Firmware/PUKEY.bin')])
package('ADV',base+[(save,'Games/PGS/state.sav')])
package('Update',base)
kit=root.parent/'GoldDeck'
source=[p for p in root.iterdir() if p.suffix in ('.md','.py','.inc','.cpp')]
source+=[root.parent/'SideEffects/lcd.inc',kit/'build.py',*(kit/'board').glob('*')]
package('Source',[(p,p.relative_to(root.parent).as_posix()) for p in sorted(source) if p.is_file()])
(release/f'SHA256SUMS-{version}.txt').write_text('\n'.join(manifest)+'\n','ascii')

preview=root/'Preview'
def frame(label):
    with Image.open(preview/f'PGS-{label}.png') as im:return im.convert('RGB')
sheet=Image.new('RGB',(1440,1080))
for i,label in enumerate(('title','bar','deal','pick','sip007','cards','explore','doorway','side','collect','soul','lastChoice')):
    sheet.paste(frame(label).resize((480,270),0),(i%3*480,i//3*270))
sheet.save(release/f'PukeyGoddess-{version}.png')
def motion(stem,count):
    return [(f'{stem}{i:03}',90 if i%3==2 else 80) for i in range(count)]
def gif(stem,sequence):
    frames=[frame(label).resize((480,270),0) for label,_ in sequence]
    frames[0].save(release/(stem+'.gif'),save_all=True,append_images=frames[1:],
                   duration=[ms for _,ms in sequence],loop=0,disposal=2)
walk=[('explore',1100)]+motion('walk',69)+motion('wisp',14)+[('soul',1550),('absorbed',1150)]
gif('PGS-Bar-'+version,walk)
duel=motion('anim',20)+[('bar',1000)]+motion('idle',16)+motion('glass',12)
duel+=motion('sip',40)+motion('cut',23)+motion('tilt',5)+[('cards',1100),('checked',800)]
gif('PukeyGoddess-'+version,duel+walk)

# OpenCode only serves files inside the workspace. Mirror generated outputs
# to the existing external folders after packaging, never the other way round.
for folder,pattern in ((preview,'PGS-*.png'),(release,f'*{version}*')):
    mirror=folder.with_name(folder.name+'-D')
    if mirror.is_dir() and not folder.samefile(mirror):
        for path in folder.glob(pattern):
            if path.is_file():copy2(path,mirror/path.name)
