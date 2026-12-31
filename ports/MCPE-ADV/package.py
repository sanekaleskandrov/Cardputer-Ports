from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
from hashlib import sha256
from PIL import Image

root=Path(__file__).resolve().parent
deck=root/'BinDeck'
game=deck/'Games/MC'
files=[game/'ART.BIN',game/'SOUND.PCM']
for slot in range(3):
    f=game/f'WORLD{slot+1}.SAV'
    assert f.read_bytes()==b''.join(b'MCPE030!'+bytes([slot,b])+bytes(33*512-10) for b in range(2))
    files.append(f)
files.append(deck/'Firmware/MCPE.bin')
manifest=root/'SHA256.txt'
manifest.write_text(''.join(f'{sha256(f.read_bytes()).hexdigest()}  {f.relative_to(deck).as_posix()}\n' for f in files))

def pack(name,base,paths):
    path=root/(name+'.zip')
    with ZipFile(path,'w',ZIP_DEFLATED,compresslevel=9) as z:
        for f in paths:z.write(f,f.relative_to(base).as_posix())
    with ZipFile(path) as z:assert z.testzip() is None
    print(path.name,path.stat().st_size)

pack('MCPE-Cardputer-ADV',deck,files)
source=[f for f in root.iterdir() if f.suffix in ('.md','.py','.inc','.cpp','.h')]
pack('MCPE-ADV-source',root,sorted(source)+sorted((root/'board').glob('*')))
for sheet,frames in [('models',['pig','cow','sheep','chicken']),('menus',['title','create','inventory','craft'])]:
    collage=Image.new('RGB',(962,542))
    for i,name in enumerate(frames):
        im=Image.open(root/(name+'.png'))
        collage.paste(im.resize((480,270),Image.Resampling.NEAREST),(482*(i%2),272*(i//2)))
    collage.save(root/(sheet+'.png'))
pack('MCPE-ADV-preview',root,sorted(root.glob('*.png'))+[root/'preview.mp4'])
