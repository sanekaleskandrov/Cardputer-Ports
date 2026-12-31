from pathlib import Path
from PIL import Image,ImageDraw
import sys,shutil,json

root=Path(__file__).resolve().parent
store=root.parents[1]/'store'
sys.path.insert(0,str(store))
import live,pack

dest=store/'v2/games/PUKEY'
data=dest/'data'
data.mkdir(exist_ok=True)
app=(root/'BinDeck/Firmware/PUKEY.bin').read_bytes()
pack.verify(app)
assert all(tag in app for tag in (b'/games/PUKEY/',b'GOLD-PGS-SAVE01',b'0.3.1'))
(dest/'game.bin').write_bytes(app)
for part in (root/'BinDeck/Games/PUKEY').glob('*.BIN'):
    shutil.copyfile(part,data/part.name)
assert len(list(data.iterdir()))==44
shots=list((root/'Preview').glob('PUKEY-*.png'))
assert len(shots)==270
for p in shots:
    original=root.parent/'PukeyGoddess/Preview'/p.name.replace('PUKEY','PGS')
    assert p.read_bytes()==original.read_bytes(),p.name
print('270 matching screenshots')
for n,name in enumerate(('pick','cards','explore'),1):
    shutil.copyfile(root/'Preview'/f'PUKEY-{name}.png',dest/f'{n}.png')
cover=Image.open(root/'Preview/PUKEY-toast.png')
cover.crop((40,0,680,360)).save(dest/'cover.png')
im=Image.new('RGB',(144,144),'#18091f')
d=ImageDraw.Draw(im)
d.rounded_rectangle((4,4,139,139),31,'#410d39',outline='#e45495',width=5)
d.rounded_rectangle((12,12,131,131),25,'#270821')
d.line((72,75,72,112),fill='#ffecfd',width=8)
d.rounded_rectangle((46,110,98,118),4,'#ffecfd')
d.polygon([(19,37),(125,37),(72,91)],'#ffe1f2')
d.polygon([(34,43),(110,43),(72,82)],'#900f58')
d.polygon([(43,52),(101,52),(72,82)],'#ff3c90')
d.line((53,56,70,72),fill='#ffadce',width=6)
d.line((76,57,102,18),fill='#facc86',width=4)
d.ellipse((77,25,100,48),'#ee1548',outline='#ff739e',width=3)
d.ellipse((82,29,89,36),'white')
for x,y,r in [(36,83,12),(112,90,9),(54,22,8)]:
    d.polygon([(x,y-r),(x+3,y-3),(x+r,y),(x+3,y+3),(x,y+r),(x-3,y+3),(x-r,y),(x-3,y-3)],'#ffda89')
im.save(dest/'icon.png')
rows=live.build()
assert rows==live.build()
row=rows['PUKEY']
assert row[10]=='V' and row[6]=='325422924' and row[2]=='31'
assert row[8]==pack.digest((root.parent/'PukeyGoddess/BinDeck/Firmware/PUKEY.bin').read_bytes())
assert (store/'v2/PUKEY.BIN').read_bytes()==app
assert (store/'v2/PUKEY.TXT').read_bytes()==(store/'v2/live/PUKEY.TXT').read_bytes()
for f in data.iterdir():
    assert (store/'v2/PUKEY'/f.name).read_bytes()==f.read_bytes()
print('|'.join(row))
