"""Package the verified standalone release with the store-specific RAM loader."""
from array import array
import json,shutil,sys
from pathlib import Path
from zipfile import ZipFile
from PIL import Image,ImageEnhance

build=Path(__file__).resolve().parent
source=build.parent/'LongDrive-ADV'
store=build.parents[1]/'store'
sys.path.insert(0,str(store))
import pack

dest=store/'v2/games/LONGDRIV'
meta=json.loads((dest/'game.json').read_text('utf8'))
app=(build/'BinDeck/Firmware/LONGDRIV.bin').read_bytes()
pack.verify(app)
assert b'/games/TLD/state.sav' in app and b'GOLD-TLD-SAVE01' in app
release=source/'Release/LongDrive-ADV-0.2.0.zip'
assert pack.digest(release.read_bytes())==release.with_name(release.stem+'-SHA256SUMS.txt').read_text().split()[0]
data=dest/'data'
data.mkdir(exist_ok=True)
with ZipFile(release) as archive:
    assert pack.digest(archive.read('Firmware/LONGDRIV.bin'))==meta['previous']
    for path in (source/'BinDeck/Games/TLD').glob('*.bin'):
        name=path.name.upper()
        assert f'/GAMES/LONGDRIV/{name}'.encode() in app
        assert path.read_bytes()==archive.read('Games/TLD/'+path.name)
        shutil.copyfile(path,data/name)
assets={p.name:p for p in data.iterdir()}
assert len(assets)==9 and sum(p.stat().st_size for p in assets.values())==90319165
pack.manifest(assets)
(dest/'game.bin').write_bytes(app)
for i,shot in enumerate(('road','cab','spawn'),1):
    p=build/'Preview'/f'TLD-{shot}.png'
    assert p.read_bytes()==(source/'Preview'/p.name).read_bytes()
    shutil.copyfile(p,dest/f'{i}.png')

# Use a clean lake frame from the supplied menu bank, without menu buttons.
with assets['MENU.BIN'].open('rb') as f:
    f.seek(28160+480*64800)
    pixels=array('H',f.read(64800))
    pixels.byteswap()
cover=Image.frombytes('RGB',(240,135),pixels.tobytes(),'raw','BGR;16')
cover=cover.crop((24,12,232,129)).resize((720,405),Image.Resampling.NEAREST)
ImageEnhance.Contrast(cover).enhance(1.12).save(dest/'cover.png')
icon=Image.open(build/'Preview/TLD-road.png').crop((270,174,450,354))
icon.resize((144,144),Image.Resampling.NEAREST).save(dest/'icon.png')
print('LONGDRIV',len(app),pack.digest(app))
