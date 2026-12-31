from scenes import *
from PIL import ImageFont,ImageDraw

art=bytearray()
defs=[]
def label(n):defs.append(f'constexpr int {n}={len(art)};')
def add(n,im):
    label(n);v=np.asarray(im)
    art.extend(np.where(v[:,:,3]<90,0,np.maximum(1,pixels(v))).astype('>u2').tobytes())

for (k,m),budget in zip(car().items(),[1600,240,135,135,220,54,170]):
    label(k+'Geo')
    if k=='body':
        v,f,c=vehicle_lod([(*part,0)for part in m],[(0,np.zeros(3))],2130,True)
    else:v,f,c=geom(m,budget,False)
    if k in ['hood','lid','driver']:
        c=c.copy()
        mask=(c[:,0]>62)&(c[:,1]<57)&(c[:,0]>c[:,1]*1.8)
        c[mask]*=[1.86,1.94,1.77]
    art.extend(encode(v,f,c))
for k,budget in zip('cacti ko01 halott_fa villanyoszlop benzineskanna oil_can palack01 barrel post zsemle box big_rock big_rock_2 car01_coolant kolbasz'.split(),
                    [88,40,86,74,95,60,55,61,65,58,25,84,86,100,77]):
    v,f,c=geom(obj(k),budget,False)
    if k.startswith('big_rock'):v/=np.ptp(v,axis=0).max()
    if k=='cacti':v/=13.5;c*=np.array([.56,.86,.62])
    if k=='palack01':c[:]=[113,192,218]
    if k=='kolbasz':c[:]=[172,63,38]
    if not k.startswith('big_rock'):v[:,1]-=v[:,1].min()
    else:
        v[:,1]-=np.percentile(v[:,1],40)
        c[:]=c*.44+[113,74,57]
    label(k+'Geo');art.extend(encode(v,f,c))
print('geometry',len(art))
wheel=[piece for piece in car()['body']if piece[3]=='340/mesh']
v,f,c=geom(wheel,360,False)
v-=np.array([-.260587,.278878,-.360437])
from scipy.spatial.transform import Rotation
v=v@Rotation.from_euler('x',.67).as_matrix().T
label('steeringGeo');art.extend(encode(v,f,c))
for k,n in [('desert_sand2_3x3_1k_albedo.png','sand'),('road_desert_main.png','road'),('tld_sand_red_albedo.png','redSand')]:
    im=image(k).resize((64,64),Image.Resampling.BILINEAR)
    v=np.asarray(im).astype(float)
    if n=='road':
        v=(v-[54,47,38,0])*1.9+[78,77,74,0]
    else:
        v=(v-v.mean((0,1)))*2+([216,169,112,255]if n=='sand'else [190,114,74,255])
    add(n+'Map',Image.fromarray(np.clip(v,0,255).astype('u1')))
for k,n,w,h in [('settings_wood.png','wood',64,24),('newmenubutton2_keret.png','button',91,16),
    ('car01kmh_off.jpg','speedo',124,30),('car01kmhOn.jpg','glowing',124,30)]:
    add(n+'Pic',image(k).resize((w,h),Image.Resampling.LANCZOS))
label('iconPic')
for k in 'hpicon foodicon watericon pissicon shiticon pick_up sit_exit mount_dismount open_close_adjust drink_v2 hose_in push_v2'.split():
    add('ic_'+k,image(k+'.png').resize((14,14),Image.Resampling.LANCZOS))
fontdata=resource(one('liberation_sans.*fontdata$'))['data']
def caption(t,size):
    font=ImageFont.truetype(io.BytesIO(fontdata),size)
    w=int(font.getlength(t)+11)//4
    alpha=Image.new('L',(4*w,40))
    ImageDraw.Draw(alpha).text((2,19),t,fill=255,font=font,anchor='lm',stroke_width=1)
    a=np.asarray(alpha.resize((w,10),Image.Resampling.LANCZOS))//64
    return bytes([w])+np.packbits(np.stack((a&1,a>>1),axis=2),bitorder='little').tobytes()
for key,ru,en in [
    ('New','Новая игра','New game'),('Load','Загрузить','Load'),('Settings','Настройки','Settings'),
    ('Quit','Выход','Quit'),('Online','Сетевая игра','Multiplayer'),
    ('Credits','Авторы','Credits'),('Map','Карта','Map'),('Game','Игра','Game'),('Audio','Звук','Audio'),
    ('Controls','Управление','Controls'),('Peace','Мирный режим','Peaceful'),('Food','Голод','Hunger'),
    ('Drink','Жажда','Thirst'),('On','Вкл','On'),('Off','Выкл','Off'),('Play','Играть','Play'),
    ('Vehicle','Машина','Vehicle'),('Seed','Зерно','Seed'),('Route','Путь, км','Trip, km'),
    ('Lang','Язык','Language'),('Volume','Громкость','Volume'),('Shift','Коробка передач','Gearshift'),
    ('Back','Назад','Back'),('Auto','Авто','Auto'),('Manual','Ручная','Manual'),('RU','Русский','Русский'),
    ('EN','English','English'),('Saves','Сохранения','Saved trips'),('Slot','Куда записать?','Select save slot')]:
    size=38 if key in ['New','Load','Settings','Credits'] else 32
    a=caption(ru,size);b=caption(en,size)
    label('cap'+key);art.extend(bytes([len(a)])+a+b)
if len(art)%2:art.append(0)
defs.append(f'constexpr int Resident={len(art)};')
(root/'art.inc').write_text('\n'.join(defs)+'\n','ascii')
(sd/'art.bin').write_bytes(art+pixels(image('loading_screen1.jpg').resize((240,135))).astype('>u2').tobytes())
print('resident',len(art))
