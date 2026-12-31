from pathlib import Path
from zipfile import ZipFile,ZIP_DEFLATED
from hashlib import sha256
from PIL import Image
import subprocess
import imageio_ffmpeg as ff
root=Path(__file__).resolve().parent
sd=root/'BinDeck'
def pack(name,base,paths):
    dest=root/(name+'.zip')
    with ZipFile(dest,'w',compression=ZIP_DEFLATED) as z:
        for path in paths:z.write(path,path.relative_to(base).as_posix())
    with ZipFile(dest) as z:assert z.testzip() is None
    print(dest.name,dest.stat().st_size,sha256(dest.read_bytes()).hexdigest())
files=[sd/'Games/PVZ'/x for x in ('SPRITES.BIN','LAWNS.BIN','AUDIO.PCM','LAWN.SAV','MOTION.BIN')]+[sd/'Firmware/PVZ.bin']
assert files[3].read_bytes()==b''.join(b'PVZADV01'+bytes([b])+bytes(65*512-9) for b in range(2))
(root/'SHA256.txt').write_text(''.join(f'{sha256(f.read_bytes()).hexdigest()}  {f.relative_to(sd).as_posix()}\n' for f in files),encoding='ascii')
pack('PVZ-Cardputer-ADV',sd,files)
pack('PVZ-ADV-update',root,[root/name for name in ('PVZ-Cardputer-ADV.zip','install.py','README.md','SHA256.txt')])
pack('PVZ-ADV-source',root,sorted(p for p in root.iterdir() if p.suffix in ('.md','.py','.inc','.cpp','.h'))+sorted((root/'board').glob('*'))+[root/'SHA256.txt',root/'timelines.json'])
sheet=Image.new('RGB',(962,814),'#181c15')
for i,name in enumerate(['title','day','night','pool','roof','boss']):
    frame=Image.open(root/(name+'.png')).resize((480,270),Image.Resampling.NEAREST)
    sheet.paste(frame,(482*(i%2),272*(i//2)))
sheet.save(root/'gameplay.png')
sheet=Image.new('RGB',(962,814),'#181c15')
for i,name in enumerate(['dave','letter','shop','garden','article','motion']):
    frame=Image.open(root/(name+'.png')).resize((480,270),Image.Resampling.NEAREST)
    sheet.paste(frame,(482*(i%2),272*(i//2)))
sheet.save(root/'extras.png')
video=root/'preview.mp4'
print('Frames, duration:',ff.count_frames_and_secs(str(video)))
pcm=subprocess.check_output([ff.get_ffmpeg_exe(),'-loglevel','error','-i',video,'-vn','-f','s16le','-ac','1','-ar','16000','-'])
assert len(pcm)>16000*2*10 and max(memoryview(pcm).cast('h'))>1000
gif=root/'demo.gif'
subprocess.run([ff.get_ffmpeg_exe(),'-loglevel','error','-y','-ss','14','-t','25','-i',video,
    '-filter_complex','fps=15,scale=480:270:flags=neighbor,split[a][b];[a]palettegen[p];[b][p]paletteuse=dither=bayer',
    '-loop','0',gif],check=True)
pack('PVZ-ADV-preview',root,sorted(root.glob('*.png'))+[video,gif])
