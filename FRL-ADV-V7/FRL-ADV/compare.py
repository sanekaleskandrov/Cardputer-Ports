"""Compare deterministic 240x135 host captures from two exports."""
from pathlib import Path
import os,sys
tmp=Path(os.environ['TEMP'])/'opencode'
sys.path.insert(0,str(tmp/'frl-tools'))
from PIL import Image,ImageDraw,ImageFont

root=Path(__file__).resolve().parent
before=tmp/'frl-v7-baseline'
after=tmp/'frl-build'
names=('tracklist','start15','start05','garage','wheel00','design')
im=Image.new('RGB',(960,44+270*len(names)),'#10151d')
draw=ImageDraw.Draw(im)
font=ImageFont.truetype(str(Path(os.environ['WINDIR'])/'Fonts/arialbd.ttf'),20)
for col,(folder,title) in enumerate(((before,'До'),(after,'После'))):
    draw.text((col*480+240,22),title,font=font,fill='#ffce31',anchor='mm')
    for row,name in enumerate(names):
        src=(folder/(name+'.rgb')).read_bytes()
        assert len(src)==64800
        screen=Image.frombytes('RGB',(240,135),src,'raw','BGR;16')
        im.paste(screen.resize((480,270),Image.Resampling.NEAREST),(col*480,44+row*270))
im.save(root/'Textures.png')
