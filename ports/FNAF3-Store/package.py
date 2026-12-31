"""Package the verified local FN3 release for DeckDuo's live catalogue."""
from pathlib import Path
from zipfile import ZipFile
from array import array
import json,shutil,struct,sys
from PIL import Image,ImageEnhance

root=Path(__file__).resolve().parent
source=root.parent/'FNAF3-ADV'
store=root.parents[1]/'store'
sys.path.insert(0,str(store))
import pack

dest=store/'v2/games/FNAF3'
meta=json.loads((dest/'game.json').read_text('utf8'))
app=(root/'BinDeck/Firmware/FNAF3.bin').read_bytes()
pack.verify(app)
assert b'/GAMES/FN3/STATE.SAV' in app and b'GOLD-FN3-SAVE01' in app
data=dest/'data'
data.mkdir(exist_ok=True)
with ZipFile(source/'Release/FNAF3-ADV-0.1.0.zip') as archive:
    assert pack.digest(archive.read('Firmware/FNAF3.bin'))==meta['previous']
    for name in ('art.bin','audio.bin','subs.bin'):
        bank=archive.read('Games/FN3/'+name)
        assert bank==(source/'BinDeck/Games/FN3'/name).read_bytes()
        assert f'/GAMES/FNAF3/{name.upper()}'.encode() in app
        (data/name.upper()).write_bytes(bank)
assert {p.name for p in data.iterdir()}=={'ART.BIN','AUDIO.BIN','SUBS.BIN'}
pack.manifest({p.name:p for p in data.iterdir()})
(dest/'game.bin').write_bytes(app)
for i,shot in enumerate(('office','shaft','follow'),1):
    shutil.copyfile(root/f'Preview/FN3-{shot}.png',dest/f'{i}.png')

# Title background without menu text. The display bank stores big-endian RGB565.
with (data/'ART.BIN').open('rb') as f:
    f.seek(861*8)
    offset,w,h=struct.unpack('<IHH',f.read(8))
    assert offset and (w,h)==(240,135)
    f.seek(offset)
    pixels=array('H')
    pixels.fromfile(f,w*h)
    pixels.byteswap()
cover=Image.frombytes('RGB',(w,h),pixels.tobytes(),'raw','BGR;16')
cover=ImageEnhance.Brightness(cover).enhance(1.7)
cover.resize((720,405),Image.Resampling.NEAREST).save(dest/'cover.png')
icon=Image.open(dest/'2.png').convert('RGB').crop((198,87,387,276))
ImageEnhance.Brightness(icon).enhance(1.25).resize((144,144),Image.Resampling.LANCZOS).save(dest/'icon.png')
print('FNAF3:',len(app),'RAM image bytes,',sum(p.stat().st_size for p in data.iterdir()),'data bytes')
