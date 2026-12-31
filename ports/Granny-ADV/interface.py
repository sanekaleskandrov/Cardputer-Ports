"""Original UI artwork, plus Cyrillic captions and keyboard variants at LCD resolution."""
from source import *
from PIL import ImageFont,ImageFilter

def panels(bank,m,rgb565):
    indices=[]
    def mark(name):indices.append(f'constexpr int ui{name}={len(bank.rows)};\n')
    def asset(i):
        return (m.objects[i].read().image if i<100 else Image.open(work/f'textures/{i}.png')).convert('RGBA')
    def fit(im,w,h,crop=True):
        if crop:im=im.crop(im.getbbox())
        return im.resize((w,h),Image.Resampling.LANCZOS)
    def put(im,pic,x,y):
        im.alpha_composite(pic,(x-pic.width//2,y-pic.height//2))
    def caption(s,w,h,font='georgiai',color='white'):
        im=Image.new('RGBA',(2400,160))
        ImageDraw.Draw(im).text((12,0),s,font=ImageFont.truetype(font+'.ttf',88),fill=color,stroke_width=1)
        im=im.crop(im.getbbox())
        return fit(im,min(w,round(im.width*h/im.height)),h)
    def button(s,w,h):
        im=Image.new('RGBA',(w,h),(12,12,12,215))
        ImageDraw.Draw(im).rectangle((0,0,w-1,h-1),outline='white')
        put(im,caption(s,w-6,h-6),w//2,h//2)
        return im
    def sprite(im,shadow=False):
        if shadow:
            a=Image.new('RGBA',(im.width+4,im.height+4))
            a.paste((0,0,0,255),(2,2),im.getchannel('A').filter(ImageFilter.MaxFilter(3)))
            put(a,im,a.width//2,a.height//2);im=a
        bank.add(struct.pack('<HH',*im.size)+rgb565(im))
    def box(im,x,y,w,h,fill='#ededed'):
        ImageDraw.Draw(im).rounded_rectangle((x-w//2,y-h//2,x+w//2,y+h//2),2,fill=fill)
    mark('Title')
    for theme,i in enumerate([23,9,8,21]):
        base=fit(asset(i),240,135,False)
        put(base,fit(asset(52),86,38),192,23)
        for src,y in [(7,39),(34,94),(35,120)]:put(base,fit(asset(src),51,22),35,y)
        if theme==2:put(base,fit(asset(56),21,18),149,10)
        bank.add(rgb565(base))
    mark('Slot')
    for s in ['Управление','Продолжить','Controls','Resume']:
        p=Image.new('RGBA',(51,20),'#101010')
        put(p,caption(s,48,10,'times'),25,10);sprite(p)
    mark('Setup')
    for en in [False,True]:
        for i in [32,31,49,53]:
            base=fit(asset(i),240,135,False)
            if not en:
                ImageDraw.Draw(base).rectangle((0,0,55,28),fill='black')
                put(base,caption('Настройки',49,11),28,15)
                ImageDraw.Draw(base).line((5,23,50,23),fill='#aaaaaa')
            for src,s,x,y,w in [(50,'Тема игры',99,9,62),(20,'Темнее',160,9,37),(33,'Доп. замки',210,9,51),
                                (13,'Сложность',37,39,58),(29,'Музыка',94,39,39),(27,'Хромота',141,39,43),(12,'Качество',203,39,50)]:
                put(base,fit(asset(src),w,11) if en else caption(s,w,10,'georgiai' if src==50 else 'times','#ffbc47' if src==50 else 'white'),x,y)
            for x,y in [(160,23),(210,23),(94,54),(141,54),(225,74)]:box(base,x,y,10,10)
            for x,y,w in [(37,54,62),(99,23,68),(203,54,58)]:
                box(base,x,y,w,12)
                ImageDraw.Draw(base).polygon([(x+w//2-9,y-2),(x+w//2-3,y-2),(x+w//2-6,y+2)],fill='#333333')
            put(base,caption('Sound' if en else 'Звук',32,9,'times'),199,74)
            put(base,caption('Language' if en else 'Язык',38,9,'times'),198,92)
            put(base,fit(asset(17),45,14) if en else button('< Назад',45,14),30,122)
            put(base,fit(asset(37),64,15) if en else button('Далее >',64,15),201,122)
            bank.add(rgb565(base))
    mark('Level')
    descriptions=[
        ['Практика','Бабки нет дома.','Изучи дом. В нём','остались опасности.'],
        ['Легко','Бабка ходит медленнее.','Пол не скрипит.','Возможен бонусный день.'],
        ['Обычно','Возможен бонусный день.'],
        ['Сложно','Бабка ходит быстрее.','На двери ещё один замок.'],
        ['Экстрим','Она быстрее тебя.','Два лишних замка.','В доме темнее.']]
    for en in [False,True]:
        for src,lines in zip([38,15,6,18,22],descriptions):
            p=Image.new('RGBA',(112,46),(10,10,10,220))
            if en:put(p,fit(asset(src),112,46),56,23)
            else:
                d=ImageDraw.Draw(p);d.rectangle((0,0,111,45),outline='white')
                d.line((27,14,85,14),fill='#cccccc')
                for j,s in enumerate(lines):put(p,caption(s,106,9 if j==0 else 8),56,8 if not j else 9+j*10)
            sprite(p)
    mark('Check')
    sprite(fit(asset(30),10,9))
    mark('Pause')
    for en in [False,True]:
        im=fit(asset(817),186,110)
        if not en:
            d=ImageDraw.Draw(im)
            d.rectangle((3,3,44,13),fill='#171717');d.rectangle((62,37,124,51),fill='#171717')
            put(im,caption('Настройки',52,10),31,9)
            put(im,caption('Чувствительность',91,10),93,43)
        put(im,fit(asset(366),41,10) if en else caption('Музыка',43,10,'courbd'),85,24)
        box(im,118,24,10,10)
        put(im,fit(asset(381),54,16) if en else button('В меню',54,16),42,89)
        put(im,fit(asset(880),54,16) if en else button('Продолжить',54,16),144,89)
        sprite(im)
    mark('Question')
    for en in [False,True]:
        for leave in [False,True]:
            im=fit(asset(592),194,76)
            ImageDraw.Draw(im).rectangle((2,2,191,73),fill='black')
            lines=(['Return to the main menu?','Your progress will be saved.'] if leave else ['Start a new game?','Your current progress will be lost.']) if en else (['Вернуться в главное меню?','Прогресс будет сохранён.'] if leave else ['Начать новую игру?','Текущий прогресс будет потерян.'])
            for j,s in enumerate(lines):put(im,caption(s,183,11),97,14+j*16)
            for i,src in enumerate([912,939]):
                put(im,fit(asset(src),29,15) if en else caption(['Да','Нет'][i],32,15),48+i*98,56)
            sprite(im)
    mark('Info')
    for en in [False,True]:
        im=Image.new('RGBA',(240,135),'#161616')
        d=ImageDraw.Draw(im);d.rectangle((9,4,230,64),outline='white')
        lines=['Tips:','Be quiet. She hears everything.','Anything you drop will make a noise.','Press E repeatedly to escape a bear trap.','Hide under beds or in closets.','Use headphones for the best experience.',
               'Get out of there! You only have five days!','All you need is in the house ... and be quiet.','She hears everything and Granny is crazy ...','...Good luck.'] if en else [
            'Советы:','Тише. Она всё слышит.','Упавшие вещи создают шум.','Нажимай E, чтобы вырваться из капкана.','Прячься под кроватями или в шкафах.','Лучше играть в наушниках.',
            'Выбирайся отсюда! У тебя всего пять дней!','Всё нужное есть в доме ... и не шуми.','Она всё слышит. Бабка сошла с ума ...','...Удачи.']
        for j,s in enumerate(lines):
            pic=caption(s,37 if not j else 169 if j<6 else 210,8 if j<6 else 10)
            im.alpha_composite(pic,((12 if j==0 else 56) if j<6 else 14,9 if j==0 else j*11-1 if j<6 else 69+13*(j-6)))
        put(im,fit(asset(37),55,14) if en else button('Далее >',55,14),120,125)
        bank.add(rgb565(im))
    mark('Days')
    for i in [421,674,392,477,664]:
        p=fit(asset(i),94 if i==664 else 75,40 if i==664 else 25)
        p.putalpha(p.getchannel('A').point(lambda a:min(255,3*a)))
        sprite(p)
    mark('End')
    for i in [894,416]:sprite(fit(asset(i),107,33))
    mark('Stance')
    for i,h in [(808,24),(650,17)]:sprite(fit(asset(i),10,h),True)
    mark('Blood')
    for i in [386,619,787]:
        a=np.array(fit(asset(i),240,135,False))
        bank.add(a[:,:,3].tobytes())
    mark('Item')
    source=[890,635,567,684,810,535,462,891,356,732,378,836,463,512,533,427,700,603,754,0,547,588,712,900,472,724,724,502,502,502,738,531,560,636,883]
    names=re.findall(r'\{"([^"]+)","([^"]+)"\}',(root/'locale.inc').read_text('utf8').split('};return names')[0])
    assert len(names)==len(source)
    for en in [False,True]:
        for i,(src,pair) in enumerate(zip(source,names)):
            if src and en:
                pic=asset(src);pic=pic.crop(pic.getbbox());pic=fit(pic,min(130,round(pic.width*12/pic.height)),12)
            else:pic=caption(pair[en].capitalize(),125,12)
            sprite(pic,True)
    mark('Need')
    needs=[631,634,805,579,629,744,655,344,482,632,717,723,689,835,828,492,583,915,0,0,0,0,747,0,853,0,0,0,0,0,670,0,644,0,0]
    for en in [False,True]:
        for src,pair in zip(needs,names):
            if en and src:
                pic=asset(src);pic=pic.crop(pic.getbbox());pic=fit(pic,min(188,round(pic.width*12/pic.height)),12)
            else:pic=caption(('Needed: ' if en else 'Нужно: ')+pair[en].lower(),186,12)
            sprite(pic,True)
    mark('Message')
    for en in [False,True]:
        for src,s in [(716,'Пусто.'),(510,'Эта дверь заперта.'),(587,'Надо выбраться из этого дома.'),(792,'У меня появился ещё один день.')]:
            pic=asset(src);pic=pic.crop(pic.getbbox())
            sprite(fit(pic,min(183,round(pic.width*12/pic.height)),12) if en else caption(s,183,12),True)
    mark('Practice')
    for en in [False,True]:
        if en:sprite(fit(asset(524),166,100),True)
        else:
            p=Image.new('RGBA',(166,100))
            for j,s in enumerate(['Практика','Отличная работа!','Ты выбрался из дома.','Теперь попробуй сбежать,','когда Бабка дома.']):
                put(p,caption(s,160,14 if j==0 else 11),83,10 if not j else 24+16*j)
            sprite(p,True)
    # Keep the new prop in the small update bank. The workbench transforms
    # describe how the three loose pieces fit together in the source scene.
    from actors import mesh,component,pp,matrix,pos,surface,packet
    pts=[];colors=[]
    for i in [2481,2337,2390]:
        v,uv,parts,_=mesh(pp(component(i,'MeshFilter').m_Mesh))
        f,col=surface(v,uv,np.vstack(parts),452,450)
        p=v@matrix(i)[:3,:3].T+pos(i)
        pts.append(p[f]);colors.append(col)
    p=np.vstack(pts)
    p-=(p.max((0,1))+p.min((0,1)))/2
    p=p[:,:,[1,2,0]]*[1,1,-1]/np.ptp(p,axis=(0,1)).max()
    mark('Gun')
    bank.add(packet(p,np.concatenate(colors)))
    mark('Count')
    (root/'ui.inc').write_text(''.join(indices),'ascii')
