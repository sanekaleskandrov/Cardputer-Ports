"""Verify the supplied PIZ release and package the DeckDuo edition."""
from array import array
from pathlib import Path
from zipfile import ZipFile
import json,shutil,struct,sys
from PIL import Image,ImageEnhance

root=Path(__file__).resolve().parent
source=root.parent/'FFPS-ADV'
store=root.parents[1]/'store'
sys.path.insert(0,str(store))
import pack

dest=store/'v2/games/FFPS'
meta=json.loads((dest/'game.json').read_text('utf8'))
app=(root/'BinDeck/Firmware/FFPS.bin').read_bytes()
pack.verify(app)
assert b'/GAMES/PIZ' in app and b'GOLD-PIZ-SAVE01' in app and b'/games/PIZ/state.sav' in app
hashes={line.split()[1]:line.split()[0] for line in (source/'SHA256.txt').read_text().splitlines()}
assert hashes['Firmware/FFPS.bin']==meta['previous']
data=dest/'data'
data.mkdir(exist_ok=True)
with ZipFile(source/'FFPS-Cardputer-ADV.zip') as archive:
    assert set(archive.namelist())==set(hashes)
    for path,sha in hashes.items():
        bank=archive.read(path)
        assert pack.digest(bank)==sha and (source/'BinDeck'/path).read_bytes()==bank
        if path.startswith('Games/PIZ/') and path.endswith('.bin'):
            name=Path(path).name.upper()
            assert f'/GAMES/FFPS/{name}'.encode() in app
            (data/name).write_bytes(bank)
assets={p.name:p for p in data.iterdir()}
assert set(assets)=={'ART.BIN','AUDIO.BIN','SUBS.BIN'}
pack.manifest(assets)
(dest/'game.bin').write_bytes(app)
for i,shot in enumerate(('plan','lure','scare'),1):
    p=root/'Preview'/f'PIZ-{shot}.png'
    assert p.read_bytes()==(source/'Preview'/p.name).read_bytes()
    shutil.copyfile(p,dest/f'{i}.png')

# Use the port's title layers, offset to clear DeckDuo's vertical game list.
with assets['ART.BIN'].open('rb') as f:
    def picture(index):
        f.seek(index*8)
        offset,w,h=struct.unpack('<IHH',f.read(8))
        f.seek(offset)
        pixels=array('H')
        pixels.fromfile(f,w*h)
        pixels.byteswap()
        return Image.frombytes('RGB',(w,h),pixels.tobytes(),'raw','BGR;16')
    cover=picture(2800)
    title=Image.new('RGBA',(240,135))
    for index,x,y in [(2889,85,28),(2892,58,33),(2890,71,10),(2891,95,1)]:
        layer=picture(index)
        mask=Image.new('L',layer.size)
        mask.putdata([255 if any(c) else 0 for c in layer.get_flattened_data()])
        title.paste(layer,(x,y),mask)
    title=title.crop((58,0,181,135)).resize((104,114),Image.Resampling.NEAREST)
    cover.paste(title,(105,21),title)
    ImageEnhance.Brightness(cover).enhance(.76).resize((720,405),Image.Resampling.NEAREST).save(dest/'cover.png')
icon=Image.open(root/'Preview/PIZ-pizza.png').crop((96,147,309,360))
icon.resize((144,144),Image.Resampling.NEAREST).save(dest/'icon.png')
print('FFPS',len(app),pack.digest(app),sum(p.stat().st_size for p in assets.values()))
