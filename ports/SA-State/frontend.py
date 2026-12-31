"""Adapt the PC HUD, menu screens, fonts and map tiles to the LCD."""
from assets import *
from PIL import ImageFilter

def rgb565(im):
    r,g,b=np.asarray(im.convert('RGB'),dtype='u2').transpose(2,0,1)
    return (((r>>3)<<11)|((g>>2)<<5)|(b>>3)).astype('<u2')

fonts=dict(textures(read('models/fonts.txd')))
hud=dict(textures(read('models/hud.txd')))
def glyph(font,i):
    x=i%16*64;y=i//16*80
    glyph=fonts[font].getchannel('A').crop((x,y,x+64,y+80))
    bounds=glyph.point(lambda a:255 if a>112 else 0).getbbox()
    return glyph.crop(bounds) if bounds else None
def title(s,height,gothic=False):
    letters=[]
    # This localization puts the additional Cyrillic capitals after Z.
    russian=dict(zip('БФГДЖИЙЛЗЦЩВПЧШТЪЫЬЭЮЯМН',''.join(chr(i) for i in range(181,205))))
    # В, Н, М and Т have dedicated glyphs. Latin B/H/T look like b/h/t here.
    latin=dict(zip('АЕКОРСУХ','AEKOPCYX'))
    for ch in s:
        if ch==' ':
            letters.append(Image.new('L',(height//2,height)));continue
        ch=latin.get(ch,ch)
        i=ord(ch)-32 if gothic else ord(russian[ch]) if ch in russian else 155+ord(ch)-65
        im=glyph('font2' if gothic else 'font1',i)
        h=height if not gothic or ch.isupper() else round(height*.73)
        letters.append(im.resize((max(2,round(im.width*h/im.height)),h),Image.Resampling.LANCZOS))
    mask=Image.new('L',(sum(g.width+1 for g in letters),height))
    x=0
    for g in letters:mask.paste(g,(x,height-g.height));x+=g.width+1
    return mask
def write(im,x,y,s,h,col,gothic=False):
    mask=title(s,h,gothic)
    if mask.width>206:mask=mask.resize((206,h))
    if x is None:x=(240-mask.width)//2
    im.paste((0,0,0),(x+1,y+1,x+1+mask.width,y+1+h),mask)
    im.paste(col,(x,y,x+mask.width,y+h),mask)
def lcd(im):
    return im.convert('RGB').resize((240,135),Image.Resampling.LANCZOS)
def plate(fp,im):
    fp.write(rgb565(im).astype('>u2').tobytes().ljust(65024,b'\0'))

with (out/'menus.bin').open('wb') as fp:
    wide='modloader/16 9 loadscreens remastered/models/txd/loadscs.txd'
    art=dict(textures(read(wide if wide in files else 'models/txd/loadscs.txd')))
    for k in ['title_pc_us','loadsc2','loadsc3','loadsc4','loadsc5','loadsc6','loadsc7','loadsc8','loadsc9','loadsc10','loadsc11','loadsc12','loadsc13','loadsc14']:
        plate(fp,lcd(art[k]))
    backs=dict(textures(read('models/fronten2.txd')))
    headings={'Main Menu':'ГЛАВНОЕ МЕНЮ','Pause Menu':'ПАУЗА','Options':'НАСТРОЙКИ',
              'Briefs':'СВОДКА','Stats':'СТАТИСТИКА'}
    for lang in range(2):
      for heading,bg,ru,en in [
        ('Main Menu','back2','НОВАЯ ИГРА|ЗАГРУЗИТЬ|НАСТРОЙКИ','START GAME|LOAD GAME|OPTIONS'),
        ('Pause Menu','back3','ПРОДОЛЖИТЬ|КАРТА|СВОДКА|СТАТИСТИКА|СОХРАНИТЬ|ЗАГРУЗИТЬ|НАСТРОЙКИ|В ГЛАВНОЕ МЕНЮ',
                              'RESUME|MAP|BRIEFS|STATS|SAVE GAME|LOAD GAME|OPTIONS|MAIN MENU'),
        ('Options','back5','СУБТИТРЫ|ЗВУК|РАДАР|ЯЗЫК|НАЗАД','SUBTITLES|AUDIO|RADAR|LANGUAGE|BACK'),
        ('Briefs','back4','ЦЕЛЬ|ДИСТАНЦИЯ','OBJECTIVE|DISTANCE'),
        ('Stats','back7','УВАЖЕНИЕ|ГРАФФИТИ|ПРЕДМЕТЫ|ДЕНЬГИ|ЗДОРОВЬЕ','RESPECT|TAGS|PICKUPS|MONEY|HEALTH')]:
        items=(en if lang else ru).split('|')
        info=heading in ('Briefs','Stats')
        for sel in ([-1] if info else range(len(items))):
            im=lcd(backs[bg])
            write(im,9,4,heading if lang else headings[heading],17 if lang else 15,(178,202,223),bool(lang))
            for i,s in enumerate(items):
                y=28+i*(13 if len(items)>5 else 35 if heading=='Briefs' else 19)
                h=9 if len(items)>5 else 10
                x=30 if info or heading=='Options' else (240-title(s,h).width)//2
                if i==sel:
                    arrow=hud['arrow'].resize((11,11),Image.Resampling.LANCZOS)
                    im.paste(arrow,(x-15,y-1),arrow)
                write(im,x,y,s,h,(255,255,255) if sel==i else (155,188,216))
            plate(fp,im)
    plate(fp,lcd(art['loadsc1']))

def sprite(im,w,h):
    a=im.resize((w,h),Image.Resampling.LANCZOS)
    return np.where(np.asarray(a.getchannel('A'))>90,rgb565(a),0xf81f).astype('<u2').tobytes()

with (out/'hud.bin').open('wb') as fp:
    # 8-bit coverage for the original Pricedown numerals, star and punctuation.
    for i in [*range(144,154),4,154]:
        g=glyph('font1',i)
        if 144<=i<154:g=g.filter(ImageFilter.MinFilter(7))
        dst=Image.new('L',(7,10))
        dst.paste(g.resize((3 if i==154 else 7,7 if i==154 else 10),Image.Resampling.LANCZOS),(2 if i==154 else 0,1 if i==154 else 0))
        fp.write(dst.tobytes())
    fp.write(glyph('font2',61).resize((11,11),Image.Resampling.LANCZOS).tobytes())
    fp.write(b'\0')
    for k in ['centre','north','cj','ryder','sweet','barbers','pizza','waypoint','spray']:
        fp.write(sprite(hud['radar_'+k],10,10))
    fp.write(sprite(hud['radardisc'],23,23))
    fp.write(bytes(4096-fp.tell()))
    weapons={int(r[0]):r[2] for r in records('data/default.ide',('weap',))}
    stats={}
    for line in read('data/weapon.dat').decode('latin1').splitlines():
        s=line.split()
        if len(s)>15 and s[0]=='$' and s[14]=='1':stats[int(s[5])]=(int(float(s[4])),int(s[9]),int(s[10]))
    for model in [0,*range(346,373)]:
        im=next((v for k,v in txd(weapons.get(model,'')).items() if k.endswith('icon')),hud['fist'])
        fp.write((struct.pack('<HHH',*stats.get(model,(0,0,0)))+sprite(im,22,22)).ljust(1024,b'\0'))
    assert fp.tell()==32768
    for ch in range(32,96):
        dst=Image.new('L',(6,8))
        if ch!=32:
            i=ch-32;x=i%16*64;y=i//16*80
            g=fonts['font1'].getchannel('A').crop((x,y+10,x+64,y+65))
            bounds=g.point(lambda a:255 if a>112 else 0).getbbox()
            if bounds:
                w=min(6,max(2,round((bounds[2]-bounds[0])*.145)))
                g=g.crop((bounds[0],0,bounds[2],55))
                dst.paste(g.resize((w,8),Image.Resampling.LANCZOS),((6-w)//2,0))
        a=np.array(dst)
        fp.write(((a[:,::2]&240)|(a[:,1::2]>>4)).tobytes())
    water=dict(textures(read('models/particle.txd')))
    for k,ch in [('waterclear256','R'),('waterwake','A')]:
        fp.write(water[k].getchannel(ch).resize((32,32),Image.Resampling.LANCZOS).tobytes())
    assert fp.tell()==36352
    for k in ('chicken','burgershot','tshirt','ammugun','gym','tattoo','bigsmoke','diner'):
        fp.write(sprite(hud['radar_'+k],10,10))

radar=Image.new('RGB',(1536,1536))
for i in range(144):
    im=next(iter(txd('radar%02d'%i).values()))
    radar.paste(im,(i%12*128,i//12*128))
with (out/'map.bin').open('wb') as fp:
    fp.write(rgb565(radar.resize((120,120),Image.Resampling.LANCZOS)).tobytes().ljust(29184,b'\0'))
    indexed=radar.quantize(256,dither=Image.Dither.NONE)
    colors=Image.new('P',(256,1));colors.putpalette(indexed.getpalette());colors.putdata(range(256))
    fp.write(rgb565(colors).tobytes())
    a=np.pad(np.asarray(indexed),48,mode='edge')
    for y in range(33):
        for x in range(33):fp.write(a[y*48:y*48+96,x*48:x*48+96].tobytes())
