from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
from hashlib import sha256
from PIL import Image
import subprocess
import imageio_ffmpeg as ff

root=Path(__file__).resolve().parent
sd=root/'BinDeck'
paths=['Games/COMMUTE/'+n for n in ('DASH.BIN','ROADS.BIN','RADIO.PCM','MESH.BIN','TRIPS.SAV')]+['Firmware/COMMUTE.bin']
assert (sd/paths[4]).read_bytes()==b''.join(b'DNCADV01'+bytes([b])+bytes(65*512-9) for b in range(2))
hashes=''.join(f'{sha256((sd/p).read_bytes()).hexdigest()}  {p}\n' for p in paths)
(root/'SHA256.txt').write_text(hashes,encoding='ascii')
def pack(name,base,files):
    dest=root/(name+'.zip')
    with ZipFile(dest,'w',compression=ZIP_DEFLATED) as z:
        for path in files:z.write(path,path.relative_to(base).as_posix())
    with ZipFile(dest) as z:assert z.testzip() is None
    print(dest.name,dest.stat().st_size,sha256(dest.read_bytes()).hexdigest())
pack('Commute-Cardputer-ADV',sd,[sd/p for p in paths])
pack('Commute-3D-update',sd,[sd/paths[3],sd/paths[-1]])
src=[p for p in root.iterdir() if p.suffix in ('.md','.py','.inc','.cpp','.h')]
pack('Commute-ADV-source',root,sorted(src)+sorted((root/'board').glob('*')))
sheet=Image.new('RGB',(962,542),'#191716')
for i,name in enumerate(['drive','close','boat','night']):
    frame=Image.open(root/(name+'.png')).resize((480,270),Image.Resampling.NEAREST)
    sheet.paste(frame,(482*(i%2),272*(i//2)))
sheet.save(root/'gameplay.png')
video=root/'preview.mp4'
print('Frames, duration:',ff.count_frames_and_secs(str(video)))
pcm=subprocess.check_output([ff.get_ffmpeg_exe(),'-loglevel','error','-i',video,'-vn','-f','s16le','-ac','1','-ar','16000','-'])
assert len(pcm)>16000*2*10 and max(memoryview(pcm).cast('h'))>1000
pack('Commute-ADV-preview',root,sorted(root.glob('*.png'))+[video])
