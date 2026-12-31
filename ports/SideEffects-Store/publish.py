from pathlib import Path
import sys,shutil,struct,hashlib
from PIL import Image,ImageDraw

root=Path(__file__).resolve().parent
store=root.parents[1]/'store'
sys.path.insert(0,str(store))
import live,pack

dest=store/'v2/games/SIDEFX'
data=dest/'data'
data.mkdir(exist_ok=True)
src=root/'BinDeck/Games/SIDEFX'
game=(root/'BinDeck/Firmware/SIDEFX.bin').read_bytes()
pack.verify(game)
assert all(s in game for s in (b'/games/SIDEFX/',b'GOLD-SFX-SAVE01',b'/GAMES/SFX/STATE.SAV',b'effects.dat'))
(dest/'game.bin').write_bytes(game)
for name in ['clinic.bin','models.bin','rooms.bin','skin.bin','morph.bin','trial.bin','effects.dat']:
    shutil.copyfile(src/name,data/name.upper())
assert len(list(data.iterdir()))==7
fx=(data/'EFFECTS.DAT').read_bytes()
assert len(fx)==637519
for i in range(39):
    offset,n=struct.unpack_from('<II',fx,8*i)
    assert n and offset>=512 and offset+n<=len(fx)
    if i>=35:assert (offset,n)==(560640,76879)
for target,name in [('cover','across'),('1','full'),('2','offer'),('3','swallow')]:
    shutil.copyfile(root/'Preview'/f'SIDEFX-{name}.png',dest/(target+'.png'))
im=Image.new('RGB',(144,144),'#05141b')
d=ImageDraw.Draw(im)
d.ellipse((6,6,137,137),'#12373b',outline='#35706d',width=4)
d.ellipse((16,16,127,127),'#082129')
capsule=Image.new('RGBA',im.size)
d=ImageDraw.Draw(capsule)
d.rounded_rectangle((14,49,131,105),27,'#020a10')
d.rounded_rectangle((12,43,131,99),28,'#d80937')
d.rounded_rectangle((72,43,131,99),28,'#e1f3eb')
d.rectangle((72,43,102,99),'#e1f3eb')
d.line((72,44,72,98),'#38232e',3)
d.rounded_rectangle((29,50,62,57),3,'#ff7781')
d.rounded_rectangle((79,50,111,57),3,'white')
d.line((33,91,67,91),'#900c30',5)
d.line((78,91,110,91),'#91bbba',5)
cap=capsule.rotate(43,resample=Image.Resampling.BICUBIC)
im.paste(cap,mask=cap.getchannel('A'));im.save(dest/'icon.png')
before={p:p.read_bytes() for p in (store/'v2/live').iterdir() if p.is_file()}
rows=live.build()
assert len(rows)==13 and live.build()==rows
row=rows['SIDEFX']
assert row[8]==pack.digest((root.parent/'SideEffects/BinDeck/Firmware/SIDEFX.bin').read_bytes())
for p,b in before.items():
    if p.name.startswith('catalog'):assert p.read_bytes().startswith(b)
    elif p.name!='games.json':assert p.read_bytes()==b,p
print('|'.join(row))
