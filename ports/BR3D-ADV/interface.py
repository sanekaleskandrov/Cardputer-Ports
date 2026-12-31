"""Build the SD-resident menu art, translated text masks and credit rolls."""
import json
import struct
from functools import lru_cache
from PIL import Image,ImageDraw,ImageFont
import numpy as np
from assets import dest,work,root,pack
from scene import Scene

menu=Scene(pack,'menu')
languages=['EN','EE','FR','ES','ES LATAM','IT','DE','BR','PT','ZHS','ZHT','JA','KO','RU','UA','TR','PL']
labels={lang:json.loads((work/(lang+'.translation.json')).read_text('utf8')) for lang in languages}
fonts={'RU':'Fake Receipt Cyr Ver2_2','UA':'Fake Receipt Cyr Ver2_2','JA':'NotoSansJP-Regular_japanese_new',
       'ZHS':'NotoSansSC-Regular_simplified chinese_new','ZHT':'NotoSansTC-Regular_traditional chinese_new',
       'KO':'NotoSansKR-Regular_korean_new','TR':'NotoSans-Regular_new','PL':'NotoSans-Regular_new'}

@lru_cache(None)
def font(lang):
    return ImageFont.truetype(str(work/(fonts.get(lang,'fake receipt')+'.font')),36)

def line(text,lang,width=222,height=9):
    f=font(lang)
    l,t,r,b=f.getbbox(text)
    im=Image.new('L',(max(1,r-l),max(1,b-t)))
    ImageDraw.Draw(im).text((-l,-t),text,font=f,fill=255)
    w=min(width,max(1,round(im.width*height/(38 if lang in ('JA','ZHS','ZHT','KO') else 33))))
    im=im.resize((w,height),Image.Resampling.LANCZOS)
    return im.point(lambda v:min(255,int(v*1.35)))

def art(name,size,trim=False):
    im=Image.open(work/(name+'.png')).convert('RGBA')
    if trim:im=im.crop(im.getbbox())
    return im.resize(size,Image.Resampling.LANCZOS)

header=['// Generated from the provided menu.scn and translation files.','namespace ui {']
blob=bytearray()
def sprite(symbol,name,w,h,trim=True,mask=False):
    im=art(name,(w,h),trim)
    header.append(f'constexpr Sprite {symbol}={{{len(blob)},{w},{h}}};')
    if mask:
        blob.extend(im.getchannel('A').tobytes() if trim else im.convert('L').tobytes())
    else:
        r,g,b,a=np.array(im,dtype='u2').transpose(2,0,1)
        col=(r>>3)<<11|(g>>2)<<5|(b>>3)
        blob.extend(np.where(a<100,0,np.maximum(1,col)).astype('<u2').tobytes())

header.append('struct Sprite {unsigned at;int w,h;};')
sprite('splash','ratchet 1080 posterized',240,135,False,True)
sprite('logo','logo1 main buckshot2',102,68,True,True)
sprite('deck','master vol2',96,46)
sprite('vinyl','options_vinyl disk2',44,44)
sprite('full','monitor_fullscreen',46,44)
sprite('window','monitor_windowed',46,44)
sprite('pointer','cursor xp_hover',10,11)
assert len(blob)<=72000
header.append(f'constexpr int artSize={len(blob)};')
(dest/'UI.BIN').write_bytes(blob)

keys=['START','MP_UI MULTIPLAYER','OPTIONS','CREDITS','EXIT','AUDIO/VIDEO','OPTIONS LANGUAGE','CONTROLLER',
      'RETURN','COLORBLIND_MODE','MP_TOGGLE BW','REBINDING','RESET KEYBINDS','PRESS ANY BUTTON REMAP',
      'NAVIGATE UP','NAVIGATE DOWN','NAVIGATE LEFT','NAVIGATE RIGHT','SELECT','BACK','RESTART',
      'YES','NO','DEAD','RETRY','WAIVER','WELCOME','SHELL INSERT1','SHELL INSERT2','MORE INTERESTING',
      'MORE ITEMS','FINAL SHOW1','FINAL SHOW2','FINAL SHOW3','YOURE LUCKY','THE NIGHT','DEALER','YOU',
      'CONSUME','IMPAIR','DOUBLE','LIVEROUND','LIVEROUNDS','BLANKROUND','BLANKROUNDS',
      'SHOTS FIRED','SHELLS EJECTED','DOORS KICKED','CIGS SMOKED','ML DRANK','ROUNDS BEAT','TOTAL CASH']
custom={'MUSIC':'МУЗЫКА','FAST PLAY':'УСКОРЕНИЕ','HUD':'ИНТЕРФЕЙС','ITEMS':'ПРЕДМЕТЫ','HELP':'ПОМОЩЬ',
        'SCORES':'РЕКОРДЫ','CONTINUE':'ПРОДОЛЖИТЬ','NEW GAME':'НОВАЯ ИГРА','QUIT':'ВЫЙТИ В BINDECK?',
        'PASS AND PLAY':'ИГРА НА ОДНОМ УСТРОЙСТВЕ','PLAYERS':'ИГРОКИ','CASH OUT':'ЗАБРАТЬ ДЕНЬГИ',
        'DOUBLE OR NOTHING':'ВСЁ ИЛИ НИЧЕГО','LEAVE':'ВЫЙТИ','SELF':'В СЕБЯ','TAKE':'ВЗЯТЬ',
        'SIGN':'ПОДПИСАТЬ','PAUSE':'ПАУЗА','LOOK':'ОСМОТР','EMPTY':'ПУСТО','FIRE':'ВЫСТРЕЛ',
        'SOUND':'ЗВУК','SLOT':'ЯЧЕЙКА','SHUFFLE':'ЗАРЯДИТЬ','ROUND WON':'РАУНД ВЫИГРАН',
        'STEAL':'УКРАСТЬ','UNLOCK':'ОТКРОЙТЕ ЗАЩЁЛКИ','NAME':'ИМЯ','CASH':'ВЫПЛАТА',
        'FINAL STATEMENT':'ИТОГИ ИГРЫ','INVALID NAME':'ИМЯ ОТКЛОНЕНО','NO SIGNAL':'НЕТ СИГНАЛА',
        'YOUR TURN':'ВАШ ХОД','LIVE':'БОЕВОЙ','BLANK':'ХОЛОСТОЙ','DEALERS TURN':'ХОД ДИЛЕРА',
        'NEXT ROUND':'СЛЕДУЮЩИЙ РАУНД','USE':'ИСПОЛЬЗОВАТЬ','CLASSIC':'КЛАССИКА',
        'PASS DEVICE':'ПЕРЕДАЙТЕ УСТРОЙСТВО','REMOTE':'ПУЛЬТ','REVERSE TURN ORDER':'ИЗМЕНИТЬ ПОРЯДОК ХОДОВ',
        'CUT':'ПРОВОД ПЕРЕРЕЗАН','NO CHARGES':'ЗАРЯДЫ ЗАКОНЧИЛИСЬ','SHELL':'ПАТРОН','OPEN':'ОТКРЫТЬ',
        'CONFIRM':'ПОДТВЕРДИТЬ','RELEASE':'НАРУЧНИКИ СНЯТЫ','ROUND':'РАУНД','BEST PAYOUT':'ЛУЧШАЯ ВЫПЛАТА',
        'DOOR':'ДВЕРЬ','TERMINAL':'ТЕРМИНАЛ','HEALTH':'ЗАРЯДЫ','TARGET':'ЦЕЛЬ','MENU':'МЕНЮ'}
keys+=list(custom)
items=['HANDSAW','MAGNIFIER','BEER','CIGARETTE','HANDCUFFS','MEDICINE','PHONE','ADRENALINE','INVERTER','SHOTGUN']
keys+=items+[x+' DESC' for x in items]
languagekeys=[menu.nodes[i][2]['text'] for i in range(151,168)]
keys+=languagekeys
def symbol(key):return key.replace(' ','_').replace('/','_')
header.append('enum Label {'+','.join(map(symbol,keys))+',COUNT};')
header.append('constexpr int languages=17, rollHeight=1728;')
header.append('}')
(root/'interface.h').write_text('\n'.join(header)+'\n','utf8')
with (dest/'LANG.BIN').open('wb') as out,(dest/'ROLL.BIN').open('wb') as credits:
    for lang,d in labels.items():
        for i,k in enumerate(keys):
            src=languages[languagekeys.index(k)] if k in languagekeys else lang
            text=(custom[k] if k in custom and lang=='RU' else d.get(k) or labels['EN'].get(k) or k)
            text=text.replace('%s','').strip().strip('.').strip()
            width=216
            if k in keys[41:45] or k in ['DEALER','SELF','CASH OUT','DOUBLE OR NOTHING','CONTINUE','NEW GAME']:width=90
            if k in keys[45:52] or k in keys[14:21] or k in items or k in ['MP_TOGGLE BW','COLORBLIND_MODE']:width=147
            if k in languagekeys:width=106
            multi=k.endswith(' DESC') or 25<=i<=35 or k=='IMPAIR'
            height=9 if i<9 or k in ('DEAD','RETRY','QUIT') else 8
            lines=text.splitlines() if multi else [' '.join(text.split())]
            if multi and len(lines)==1 and len(text)>38 and ' ' in text:
                pos=min((j for j,c in enumerate(text) if c==' '),key=lambda j:abs(j-len(text)/2))
                lines=[text[:pos],text[pos+1:]]
            if len(lines)>3:lines=lines[:2]+[' '.join(lines[2:])]
            lines=[line(x.strip(),src,width,height) for x in lines if x.strip()]
            im=Image.new('L',(max(x.width for x in lines),(height+2)*len(lines)-2))
            for j,img in enumerate(lines):im.paste(img,((im.width-img.width)//2,j*(height+2)))
            pixels=np.asarray(im).ravel()
            level=2 if len(pixels)<=4080 else 1
            data=np.packbits(pixels>94) if level==1 else np.packbits(((pixels[:,None]>>np.array([7,6]))&1).astype('u1'))
            buf=bytes([im.width,im.height,level,0])+data.tobytes()
            assert len(buf)<=1024,(lang,k,len(buf))
            out.write(buf.ljust(1024,b'\0'))
        roll=Image.new('L',(240,1728))
        y=0
        for index in (133,135,136,137,138,140,141,142,143,144,145,146):
            p=menu.nodes[index][2]
            if 'texture' in p:
                path=menu.external[p['texture']][1].split('/')[-1][:-4]
                logo=art(path,(96,96),False)
                logo=logo.crop(logo.getbbox())
                roll.paste(logo.convert('L'),(120-logo.width//2,y),logo.getchannel('A'))
                y+=logo.height+6
            else:
                block=d.get(p['text']) or p['text']
                for row in block.strip().splitlines():
                    if row.strip():
                        img=line(row.strip(),lang if index in (133,140) else 'TR',232,8)
                        roll.paste(img,(120-img.width//2,y))
                    y+=10 if row.strip() else 5
            y+=9
        if y>1728:raise ValueError((lang,y))
        roll=roll.crop((0,0,240,y)).resize((240,1728),Image.Resampling.NEAREST)
        credits.write(np.packbits(np.asarray(roll)>94).tobytes())
print(len(keys),'labels in',len(labels),'languages;',len(blob),'bytes menu artwork')
