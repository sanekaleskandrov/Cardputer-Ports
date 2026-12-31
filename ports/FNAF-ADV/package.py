from pathlib import Path
from zipfile import ZipFile,ZIP_DEFLATED
from hashlib import sha256
from PIL import Image
import subprocess
import imageio_ffmpeg as ff
from install import root,order,save

def pack(name,base,paths):
    dest=root/(name+'.zip')
    with ZipFile(dest,'w',compression=ZIP_DEFLATED) as z:
        for path in paths:z.write(path,path.relative_to(base).as_posix())
    with ZipFile(dest) as z:assert z.testzip() is None
    print(dest.name,dest.stat().st_size,sha256(dest.read_bytes()).hexdigest())

def montage(name,shots,cols=2):
    grid=Image.new('RGB',(480*cols,270*((len(shots)+cols-1)//cols)))
    for i,shot in enumerate(shots):
        im=Image.open(root/(shot+'.png'))
        grid.paste(im.resize((480,270),Image.Resampling.NEAREST),(i%cols*480,i//cols*270))
    grid.save(root/(name+'.png'))

sd=root/'BinDeck'
assert (sd/save).read_bytes()==b''.join(b'FNAFADV1'+bytes([b])+bytes(1024-9) for b in range(2))
(root/'SHA256.txt').write_text(''.join(f'{sha256((sd/p).read_bytes()).hexdigest()}  {p}\n' for p in order),encoding='ascii')
pack('FNAF-Cardputer-ADV',sd,[sd/p for p in order])
pack('FNAF-ADV-setup',root,[root/p for p in ('FNAF-Cardputer-ADV.zip','install.py','README.md','SHA256.txt')])
pack('FNAF-ADV-source',root,sorted(p for p in root.iterdir() if p.suffix in ('.md','.py','.inc','.cpp','.h','.json'))+sorted((root/'board').glob('*'))+[root/'SHA256.txt'])
montage('gameplay',['complete','office','stage','bonnie','cam1','chica'])
montage('menus',['options','unlocks','newspaper','custom','call','gameover'])
montage('cameras',['stage',*[f'cam{i}'for i in range(1,11)],'hall'],3)
video=root/'preview.mp4'
subprocess.run([ff.get_ffmpeg_exe(),'-loglevel','error','-y','-ss','16','-t','17','-i',video,
    '-filter_complex','fps=12,scale=480:270:flags=neighbor,split[a][b];[a]palettegen[p];[b][p]paletteuse=dither=bayer',
    '-loop','0',root/'demo.gif'],check=True)
pack('FNAF-ADV-preview',root,sorted(root.glob('*.png'))+[video,root/'demo.gif'])
