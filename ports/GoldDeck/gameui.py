"""Bake localized GameUI backgrounds, shop images and GoldSrc SPR masks."""
from world import steam, folder, rgb565, get
from arsenal import cs_names, hl_names, cs_skins
from PIL import Image, ImageDraw, ImageFont, ImageOps
import re

def bake_ui(g):
    cs=g=='CS1'
    dest=folder(g)
    game=steam/('cstrike' if cs else 'valve')
    background=Image.new('RGB',(800,600) if cs else (3840,1600))
    prefix='800' if cs else '21_9'
    for j in range(3 if cs else 7):
        for k in range(4 if cs else 15):
            background.paste(Image.open(game/f'resource/background/{prefix}_{j+1}_{chr(97+k)}_loading.tga'),(256*k,256*j))
    bg=background.crop((0,60,800,510) if cs else (500,0,3344,1600)).resize((240,135),Image.Resampling.LANCZOS)
    logo=Image.open(game/('resource/logo_game.tga' if cs else 'resource/logo.tga')).convert('RGBA')
    logo=logo.crop(logo.getbbox()).resize((110,13) if cs else (134,9),Image.Resampling.LANCZOS)
    font=ImageFont.truetype('tahomabd.ttf',9)
    with (dest/'title.bin').open('wb') as f:
        f.write(rgb565(bg))
        for ru in [False,True]:
            path='valve_russian/resource/gameui_russian.txt' if ru else 'valve/resource/gameui_english.txt'
            strings=(steam/path if (steam/path).exists() else steam/'valve/resource/gameui_english.txt').read_bytes()
            ui=dict(re.findall(r'"GameUI_GameMenu_(\w+)"\s+"([^"]+)"',strings.decode('utf-16' if strings[0]==255 else 'utf8')))
            labels=[ui['NewGame'],('Тренировка' if ru else 'Training'),
                    ui['Options']] if cs else [ui['NewGame'],ui['LoadGame'],'Выбор главы' if ru else 'Chapters',ui['Options']]
            for selected in range(len(labels)):
                im=bg.copy()
                im.paste(logo,(11,44),logo)
                draw=ImageDraw.Draw(im)
                for i,label in enumerate(labels):
                    pos=(12,68+i*14)
                    draw.text(pos,label,font=font,fill='#ffffff' if i==selected else '#b3b4aa',
                              stroke_width=1,stroke_fill='#0b100f')
                f.write(rgb565(im))
        if cs:
            for name in cs_names+['kevlar','defuser']+cs_skins+['vip']:
                name={'usp':'usp45','deagle':'deserteagle','elite':'elites','knife':'not_available'}.get(name,name)
                pic=Image.open(game/f'gfx/vgui/{name}.tga').convert('RGBA')
                size=(48,56) if name in cs_skins+['vip'] else (96,40)
                pic=ImageOps.contain(pic.crop(pic.getbbox()),size,Image.Resampling.LANCZOS)
                im=Image.new('RGB',size)
                im.paste(pic,((size[0]-pic.width)//2,(size[1]-pic.height)//2),pic)
                f.write(rgb565(im))
    def entries(name):
        lines=(game/f'sprites/{name}.txt').read_text('latin1').splitlines()
        return {t[0]:t[2:7] for s in lines if len(t:=s.split())>=7 and t[1]=='640'}
    def mask(entry,size):
        if not entry:return bytes(size[0]*size[1])
        path=game/f'sprites/{entry[0]}.spr'
        if not path.exists():path=steam/f'valve/sprites/{entry[0]}.spr'
        d=path.read_bytes()
        start=42+get('<H',d,40)[0]*3
        _,_,_,w,h=get('<5i',d,start)
        sheet=Image.frombytes('L',(w,h),d[start+20:])
        x,y,w,h=map(int,entry[1:])
        icon=sheet.crop((x,y,x+w,y+h))
        transparent=get('<i',d,12)[0]==3
        if transparent:icon=icon.point([max(d[42+3*i:45+3*i]) for i in range(255)]+[0])
        icon=icon.resize(size,Image.Resampling.LANCZOS)
        if entry[0]!='radar640':
            icon=icon.point(lambda a:min(255,max(0,(a-(0 if transparent else 18))*2)))
        return icon.tobytes()
    hud=entries('hud')
    common=[f'number_{i}' for i in range(10)]+['cross','suit_full','suit_empty']
    keys='dollar c4 defuser stopwatch buyzone rescue vipsafety bombticking d_ak47 d_m4a1 smallskull' if cs else 'flash_full flash_empty grenade'
    weapons=[entries('weapon_'+{'mp5':'mp5navy','grenade':'handgrenade'}.get(n,n)) for n in (cs_names if cs else hl_names)]
    with (dest/'hud.bin').open('wb') as f:
        for k in common+keys.split():f.write(mask(hud[k],(10,10)))
        for w in weapons:f.write(mask(w.get('ammo'),(10,10)))
        if cs:f.write(mask(hud['radar'],(40,40)))
        else:
            for w in weapons:f.write(mask(w.get('crosshair'),(13,13)))
    print(g,(dest/'title.bin').stat().st_size,(dest/'hud.bin').stat().st_size)

if __name__=='__main__':
    for game in ['CS1','HL1']:bake_ui(game)
