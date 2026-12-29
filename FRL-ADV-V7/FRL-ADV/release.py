"""Verify and package the paired BinDeck RAM image and SD assets."""
from pathlib import Path
import hashlib,os,sys,zipfile,zlib,struct
sys.path.insert(0,str(Path(os.environ['TEMP'])/'opencode/frl-tools'))
from PIL import Image

root=Path(__file__).resolve().parent
target=root.parent/'FRL-ADV-BinDeck.zip'
staging=Path(os.environ['TEMP'])/'opencode/frl-build'
report=(root/'TESTS.md').read_text(encoding='utf-8')
for name in ('FRL-RAM.bin','FRL217.PAK'):
    data=(root/'Firmware'/name).read_bytes()
    assert data==(staging/name).read_bytes()
    assert f'| {name} | {len(data)} | `{zlib.crc32(data):08x}` | `{hashlib.sha256(data).hexdigest()}` |' in report
pak=(root/'Firmware/FRL217.PAK').read_bytes()
assert pak[-5760:]==pak[-17*5760:-16*5760] and pak[-18*5760:-17*5760]==pak[-11520:-5760]
entries=0
for i in range(24*44):
    offset,count,limit=struct.unpack_from('<IHH',pak,8+i*8)
    entries+=count
    for j in range(count):
        begin,crc,n=struct.unpack_from('<IIH',pak,offset+j*36)
        assert n<=limit and begin+n<=len(pak) and zlib.crc32(pak[begin:begin+n])==crc
assert f'{entries} записей каталога' in report
shots=('home','garage','points','wheel','motor','layers','tracks','minami',
       'gunsai_drive','vinylrace','steer','link')
preview=Image.new('RGB',(960,270*(len(shots)//2)))
for i,name in enumerate(shots):
    image=Image.open(root/'device'/(name+'.png'))
    assert image.size==(480,270)
    preview.paste(image,(i%2*480,i//2*270))
preview.save(root/'Preview.png')
files=['Firmware/FRL-RAM.bin','Firmware/FRL217.PAK','README.md','TESTS.md','Preview.png','Textures.png','BMI270.txt']
with zipfile.ZipFile(target,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
    for name in files:
        data=(root/name).read_bytes()
        if name.endswith('.bin'):
            assert data[0]==233 and data[-32:]==hashlib.sha256(data[:-32]).digest()
            assert b'ACK A 0' not in data
        if name.endswith('.PAK'):assert data[:8]==b'FRL217V7'
        z.writestr(name,data)
        print(name,len(data),f'{zlib.crc32(data):08x}',hashlib.sha256(data).hexdigest())
with zipfile.ZipFile(target) as z:
    assert z.testzip() is None and all(z.read(n)==(root/n).read_bytes() for n in files)
digest=hashlib.sha256(target.read_bytes()).hexdigest()
target.with_suffix('.zip.sha256').write_text(digest+'  '+target.name+'\n',encoding='ascii')
print(target.name,target.stat().st_size,digest)
