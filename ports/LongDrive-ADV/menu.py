"""Bake the moving backdrops and two interactive button sets for the LCD."""
from convert import *
from PIL import ImageDraw, ImageFont
import cv2,textwrap

source=tmp/'menu'
fontdata=resource(one('liberation_sans.*fontdata$'))['data']
def font(size):
    return ImageFont.truetype(io.BytesIO(fontdata),size)
def lcd(im):
    return pixels(im.convert('RGB')).astype('>u2').tobytes()
def button(label,i):
    im=image('newmenubutton2_keret.png').resize((184,40),Image.Resampling.LANCZOS)
    im=Image.fromarray((np.asarray(im)*[.93,.91,.76,1]).astype('u1'))
    draw=ImageDraw.Draw(im)
    size=31
    while draw.textlength(label,font=font(size))>163:size-=1
    start=i in (1,7)
    color='#5bab26' if start else '#a21c15' if i in (6,10) else '#34342f'
    draw.text((92,19),label,font=font(size),anchor='mm',fill=color,stroke_width=1,stroke_fill='#18210d' if start else color)
    return lcd(im.resize((46,10),Image.Resampling.LANCZOS))

atlas=bytearray()
for labels in [('Продолжить','Старт','Сетевая игра','Загрузить','Настройки','Авторы','Выход','Продолжить','Сохранить','Управление','В меню'),
               ('Continue','Start','Multiplayer','Load Game','Settings','Credits','Quit','Resume','Save Game','Controls','Main Menu')]:
    for i,label in enumerate(labels):atlas.extend(button(label,i))
ref=Image.open(source/'0581.png')
atlas.extend(lcd(ref.crop((104,67,122,85)).resize((10,10),Image.Resampling.LANCZOS)))
assert len(atlas)==20440
credits=get('credits.txt').decode('utf8','replace')
lines=[s for line in credits.splitlines() for s in textwrap.wrap(line.upper(),28)]
atlas.extend(b''.join(t.encode('ascii','replace').ljust(28)+b'\0' for t in lines))
assert len(atlas)<=28000
(root/'menu.inc').write_text(f'constexpr int creditLines={len(lines)},menuAtlas={len(atlas)};\n','ascii')

def background(idx):
    im=Image.open(source/f'{idx:04}.png').convert('RGB').resize((240,135),Image.Resampling.LANCZOS)
    mask=np.zeros((135,240),'u1')
    for j in range(5):
        y=33+round(10.6*j);mask[y:y+10,4:51]=255
    mask[33:43,51:62]=255;mask[111:121,4:51]=255
    mask[:9,:20]=255;mask[1:11,191:238]=255;mask[126:134,197:238]=255
    im=Image.fromarray(cv2.inpaint(np.asarray(im),mask,3,cv2.INPAINT_TELEA))
    for title,sz,pos,tint,outline in [('The Long Drive',35,(237,1),'#ed6e0e','#622201'),
                                     (get('build_stamp.txt').decode().strip(),24,(237,127),'#e01410','#360704')]:
        stamp=Image.new('RGBA',(300,48))
        ImageDraw.Draw(stamp).text((294,3),title,font=font(sz),fill=tint,anchor='rt',stroke_width=2 if sz>24 else 1,stroke_fill=outline)
        stamp=stamp.resize((75,12),Image.Resampling.LANCZOS)
        im.paste(stamp,(pos[0]-75,pos[1]),stamp)
    return lcd(im)

# Five 20-second scenes. Timing of the Windows reference is normalized here;
# the device plays them at 6 Hz, independently of menu input and game FPS.
with (sd/'menu.bin').open('wb')as out:
    out.write(atlas.ljust(28160,b'\0'))
    for first,last in [(579,659),(0,128),(133,266),(271,419),(424,572)]:
        for idx in np.linspace(first,last,120).round().astype(int):
            out.write(background(idx))
print(len(atlas),len(lines),'lines',(sd/'menu.bin').stat().st_size)
