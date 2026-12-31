"""Verify the standalone releases and prepare DeckDuo game folders."""
from array import array
import json,shutil,struct,sys
from pathlib import Path
from zipfile import ZipFile
from PIL import Image,ImageEnhance

root=Path(__file__).resolve().parents[1]
store=root.parent/'store'
sys.path.insert(0,str(store))
import pack

def rgb565(raw,w,h):
    p=array('H',raw)
    p.byteswap()
    return Image.frombytes('RGB',(w,h),p.tobytes(),'raw','BGR;16')

def artwork(game,source,dest):
    art=(dest/'data/ART.BIN').read_bytes()
    if game=='Terraria':
        pics=json.loads((source/'catalog.json').read_text('utf8'))['images']
        off,w,h=pics[511]
        logo=rgb565(art[2*off:2*(off+w*h)],w,h)
        cover=Image.new('RGB',(240,135))
        for y in range(135):
            cover.paste(((7+y//9)*8,(32+y//5)*4,255),(0,y,240,y+1))
        for (off,w,h),top in zip(pics[649:651],(46,65)):
            pal=rgb565(art[2*off:2*off+512],256,1)
            pos=2*off+512
            for y in range(top,135):
                for x in range(240):
                    color=pal.getpixel((art[pos+min(y-top,h-1)*w+x%w],0))
                    if color!=(0,0,0):cover.putpixel((x,y),color)
        icon=Image.open(source/'Preview/TER-title.png').crop((76,6,166,96))
        key=(0,0,0)
    else:
        def image(i):
            pos,w,h=struct.unpack_from('<IHH',art,i*8)
            return rgb565(art[pos:pos+2*w*h],w,h)
        cover,logo=image(0),image(1)
        icon=Image.open(source/'Preview/SDV-coop.png').crop((348,201,420,273))
        key=logo.getpixel((0,0))
    # Keep the title to the right of DeckDuo's vertical game selector.
    mask=Image.new('L',logo.size)
    mask.putdata([0 if c==key else 255 for c in logo.get_flattened_data()])
    size=(136,round(136*logo.height/logo.width))
    cover=cover.resize((720,405),Image.Resampling.NEAREST)
    box=(3*size[0],3*size[1])
    cover.paste(logo.resize(box,Image.Resampling.NEAREST),(285,(405-box[1])//2),
                mask.resize(box,Image.Resampling.NEAREST))
    ImageEnhance.Brightness(cover).enhance(.84).save(dest/'cover.png')
    icon.resize((144,144),Image.Resampling.NEAREST).save(dest/'icon.png')

for game,folder,release,shots,expected in [
    ('Terraria','TER','Release/Terraria-ADV-0.2.0.zip',('spawn','cabin','eye'),37004963),
    ('Stardew','SDV','Stardew-Cardputer-ADV.zip',('harvest','town','jungle'),89288073)]:
    stem=game.upper()
    source=root/(game+'-ADV')
    build=root/(game+'-Store')
    dest=store/'v2/games'/stem
    meta=json.loads((dest/'game.json').read_text('utf8'))
    app=(build/'BinDeck/Firmware'/f'{stem}.bin').read_bytes()
    pack.verify(app)
    assert f'/games/{folder}/'.encode() in app
    data=dest/'data'
    data.mkdir(exist_ok=True)
    with ZipFile(source/release) as z:
        assert pack.digest(z.read(f'Firmware/{stem}.bin'))==meta['previous']
        for path in (source/'BinDeck/Games'/folder).glob('*.bin'):
            name=path.name.upper()
            assert f'/GAMES/{stem}/{name}'.encode() in app
            assert z.read(f'Games/{folder}/{path.name}')==path.read_bytes()
            shutil.copyfile(path,data/name)
    assert sum(p.stat().st_size for p in data.iterdir())==expected
    pack.manifest({p.name:p for p in data.iterdir()})
    (dest/'game.bin').write_bytes(app)
    for i,shot in enumerate(shots,1):
        frame=f'{folder}-{shot}.png'
        assert (source/'Preview'/frame).read_bytes()==(build/'Preview'/frame).read_bytes()
        shutil.copyfile(build/'Preview'/frame,dest/f'{i}.png')
    artwork(game,source,dest)
    print(stem,len(app),expected,pack.digest(app))
