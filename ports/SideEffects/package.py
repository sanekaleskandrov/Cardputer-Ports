from pathlib import Path
from zipfile import ZipFile,ZIP_DEFLATED
from hashlib import sha256
from struct import unpack_from
from PIL import Image
root=Path(__file__).resolve().parent
sd=root/'BinDeck'
manifest=[]
def package(name,entries):
    dest=root/(name+'.zip')
    with ZipFile(dest,'w',ZIP_DEFLATED) as z:
        for src,target in entries:z.write(src,target)
    with ZipFile(dest) as z:
        assert len(z.namelist())==len(entries)
        for src,target in entries:assert z.read(target)==src.read_bytes()
    manifest.append(sha256(dest.read_bytes()).hexdigest()+'  '+dest.name)
    print(dest.name,dest.stat().st_size)
files=[(f,f.relative_to(sd).as_posix()) for f in sorted((sd/'Games/SFX').glob('*'))]
assert {f.name for f,_ in files}=={'audio.bin','models.bin','rooms.bin','skin.bin','trial.bin','morph.bin','state.sav','clinic.bin'}
assets=sd/'Games/SFX'
audio=(assets/'audio.bin').read_bytes()
for i in range(39):
    offset,size=unpack_from('<II',audio,i*8)
    assert offset>=512 and size>0 and offset+size<=len(audio) and any(audio[offset:offset+size])
models=(assets/'models.bin').read_bytes()
for i in range(37):
    off,n,t,poses,_=unpack_from('<IHHHH',models,i*12)
    assert off>=512 and off+t*8+n*poses*6<=len(models) and n and t and poses
    if i==0:
        assert poses==525 and (assets/'morph.bin').stat().st_size==162*n+t
        uv=(assets/'skin.bin').read_bytes()[512+128*96:]
        assert len(uv)==t*6 and max(uv[::2])<128 and max(uv[1::2])<96
rooms=(assets/'rooms.bin').read_bytes()
cursor=512
for i in range(4):
    off,n,t,live,frames,split,first=unpack_from('<I6H',rooms,16*i)
    assert off==cursor and 0<frames and live<=n and max(n-split,split)<=1320
    assert 0<first<=t and 6*n+8*t<=33056
    cursor+=6*n+8*t+6*live*(frames-1)
assert cursor==len(rooms)
assert (sd/'Games/SFX/state.sav').read_bytes()==b''.join(bytes(496)+b'GOLD-SFX-SAVE01'+bytes([i]) for i in range(2))
files.append((sd/'Firmware/SIDEFX.bin','Firmware/SIDEFX.bin'))
files.append((root/'README.md','SideEffects/README.md'))
package('SideEffects-ADV',files)
package('SideEffects-Update',[(p,f) for p,f in files if p.name!='state.sav'])
with ZipFile(root/'SideEffects-Update.zip') as update:
    assert not any(name.lower().endswith('.sav') for name in update.namelist())
kit=root.parent/'GoldDeck'
sources=[f for f in root.iterdir() if f.suffix in ('.md','.py','.inc','.cpp','.c')]
sources+=[kit/'build.py',*sorted((kit/'board').glob('*'))]
package('SideEffects-Source',[(p,p.relative_to(root.parent).as_posix()) for p in sorted(sources)])
(root/'SHA256SUMS.txt').write_text('\n'.join(manifest)+'\n','ascii')
preview=root/'Preview'
sheet=Image.new('RGB',(1440,1620))
for i,label in enumerate(('title','mutations','across','full','offer','swallow','end','loss')):
    sheet.paste(Image.open(preview/('SFX-'+label+'.png')),(i%2*720,i//2*405))
sheet.save(preview/'SideEffects.png')
frames=[];durations=[]
def add(label,ms):
    with Image.open(preview/f'SFX-{label}.png') as im:frames.append(im.convert('RGB'))
    durations.append(ms)
add('title',1000)
for i in range(20):add(f'view{i:03}',100)
for scene in ('terminal','offer','dispenser','table'):add(scene,800)
for i in range(20,78):add(f'view{i:03}',50 if i not in (29,39,57) else 450)
add('full',850)
for i in range(16,55):add(f'demo{i:02}',100 if i<35 else 80)
add('across',750)
frames[0].save(preview/'SideEffects.gif',save_all=True,append_images=frames[1:],duration=durations,loop=0,disposal=2)
