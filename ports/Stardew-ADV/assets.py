from world import *
import re,textwrap
from functools import lru_cache
pic=lru_cache(40)(pic)
bank=bytearray(1024*8)
def add(i,im,size=None):
    if size:im=im.resize(size,Image.Resampling.LANCZOS)
    assert 0<=i<1024 and not bank[i*8+4]
    bank.extend(bytes(-len(bank)%512))
    struct.pack_into('<IHH',bank,i*8,len(bank),*im.size)
    bank.extend(pixels(im).tobytes())
def sub(src,x,y,w=16,h=16):
    if isinstance(src,str):src=pic(src)
    return src.crop((x,y,x+w,y+h))
def tile(name,i,w=16,h=16):
    src=pic(name);nx=src.width//w
    return sub(src,i%nx*w,i//nx*h,w,h)
def tint(im,rgb):
    a=np.array(im)
    a[:,:,:3]=np.clip(a[:,:,:3]*np.array(rgb),0,255)
    return Image.fromarray(a)
def title():
    cur=pic('LooseSprites/Cursors');buttons=pic('Minigames/TitleButtons.ru-RU')
    background=Image.new('RGBA',(480,270))
    for y in range(270):
        background.paste(tuple(round(a+(b-a)*min(1,y/202)) for a,b in zip((44,110,211),(159,241,255))),(0,y,480,y+1))
    for x,y,u,v,w,h in [(-23,78,0,466,152,74),(322,63,151,444,128,64),(406,121,406,462,77,43)]:
        background.alpha_composite(sub('Minigames/Clouds',u,v,w,h),(x,y))
    background.alpha_composite(sub(cur,0,733,638,151).resize((540,128)),(-30,132))
    for x in range(-20,480,256):background.alpha_composite(pic('Minigames/treestrip'),(x,213))
    add(0,background,(240,135));add(1,sub(buttons,0,0,400,187),(184,86))
    for i,k in enumerate([0,1,3]):
        for j in range(2):add(2+2*i+j,sub(buttons,74*k,187+j*58,74,58),(51,39))
    for j in range(4):add(8+j,sub('LooseSprites/map'+['','_summer','_fall','_winter'][j],0,0,300,180),(205,123))
    add(12,sub(buttons,296,187,27,19),(11,8))
    add(13,sub('Minigames/Clouds',212,839,140,151),(85,92))
    add(14,sub(cur,228,459,35,35),(19,19))
    for i in range(4):add(15+i,sub(cur,406+i*12,441,12,8),(13,9))
    add(19,sub('Portraits/Grandpa',0,0,64,64),(48,48))
def farmer():
    for style in range(6):
        base=pic('Characters/Farmer/farmer'+('_girl' if style>=3 else '')+'_base')
        hair=tint(pic('Characters/Farmer/hairstyles'),[(.68,.34,.15),(1.6,1.14,.42),(.32,.23,.27)][style%3])
        for d in range(4):
            face=[0,1,2,1][d]
            for f in range(4):
                x=[0,1,0,2][f]*16;y=32*face
                im=sub(base,x,y,16,32);top=1 if f%2 else 0
                im.alpha_composite(tint(sub('Characters/Farmer/pants',x,y,16,32),(.34,.55,.85)))
                im.alpha_composite(sub('Characters/Farmer/shirts',8*[0,1,5,3,7,9][style],[0,8,24][face],8,8),(4,15+top))
                h=[0,4,7,17,18,24][style]
                im.alpha_composite(sub(hair,h%8*16,h//8*96+face*32,16,32),(0,top))
                if d==3:im=im.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
                add(20+16*style+4*d+f,im)
def strings(name):
    r=xnb(name+'.ru-RU');data={}
    for _ in range(r.i()):
        assert r.byte()==2
        key=r.string()
        assert r.byte()==2
        data[key]=r.string()
    return data
def clean(t):
    return re.sub("[^A-ZА-Я0-9 /+.,:!?()'-]",'',t.upper().replace('Ё','Е').replace('—','-').replace('…','...'))
def lcd(t):
    return bytes(128+ord(c)-1040 if 'А'<=c<='Я' else ord(c) for c in clean(t))
actors='Abigail Alex Caroline Clint Demetrius Elliott Emily Evelyn George Gus Haley Harvey Jas Jodi Leah Lewis Linus Marnie Maru Pam Penny Pierre Robin Sam Sebastian Shane Vincent Willy Wizard ParrotBoy Grandpa Kent Birdie MrQi Dwarf Krobus Marlon Gunther Morris Sandy SafariGuy Bear Henchman Gourmand IslandParrot'.split()
partners=[0,1,5,6,10,11,14,18,20,23,24,25]
def people():
    people=actors[:29]
    dialogs=bytearray()
    festivals=[strings('Data/Festivals/'+d) for d in ['spring13','summer11','fall16','winter25']]
    for i,n in enumerate(people):
        add(120+i,sub('Portraits/'+n,0,0,64,64),(48,48))
        for j in range(3):add(150+i*3+j,sub('Characters/'+n,j*16,0,16,32))
        speech=strings('Characters/Dialogue/'+n)
        phrases=[]
        for k in ['Introduction']+[a+b for a in ('','summer_','fall_','winter_') for b in ('Mon','Tue','Wed','Thu','Fri','Sat','Sun')]+list(speech):
            if k not in speech:continue
            t=speech[k].split('#')[0].split('$')[0].split('^')[0].replace('@','фермер')
            t=clean(t)
            if 10<len(t)<=140 and t not in phrases and not '%' in speech[k]:phrases.append(t)
        assert phrases,n
        for j in range(28):
            phrase=phrases[j%len(phrases)]
            if j>=24:phrase=clean(festivals[j-24].get(n,phrase).replace('@','фермер').split('#')[0].split('$')[0]) or phrase
            raw=b'\n'.join(lcd(line) for line in textwrap.wrap(phrase,25)[:6])
            dialogs.extend(raw.ljust(160,b'\0'))
    generic=strings('Characters/Dialogue/MarriageDialogue')
    for who in partners:
        personal=strings('Characters/Dialogue/MarriageDialogue'+actors[who])
        for prefix in ('Indoor_Day','Rainy_Day','Indoor_Night','Rainy_Night'):
            phrases=[t for k,t in personal.items() if k.startswith(prefix)]
            phrases.extend(t for k,t in generic.items()if k.startswith(prefix)and k[-1].isdigit())
            for j in range(7):
                phrase=phrases[j%len(phrases)].split('#')[0].split('$')[0].split('[')[0]
                phrase=clean(phrase.replace('%farm','Стардью').replace('@','фермер'))
                raw=b'\n'.join(lcd(line)for line in textwrap.wrap(phrase or '...',25)[:6])
                dialogs.extend(raw.ljust(160,b'\0'))
    (sd/'talk.bin').write_bytes(dialogs)
    for j,n in enumerate(actors[29:]):
        if ('portraits/'+n.lower()) in names:add(604+j,sub('Portraits/'+n,0,0,64,64),(48,48))
        if n!='Grandpa':add(620+j,sub('Characters/'+n,0,0,16 if n not in ['IslandParrot','Gourmand'] else 32,32))
    add(636,pic('LooseSprites/map_island').crop((0,0,300,180)),(195,117))
    add(637,tile('Maps/springobjects',73))
    add(638,sub('Characters/Monsters/Magma Sprite',0,0))
    add(639,sub('Characters/Junimo',0,0))
    for who,n in enumerate(actors[:43]):
        sheet=pic('Portraits/'+n)
        for i in range(1,7):
            if i>=sheet.width//64*(sheet.height//64):break
            face=tile('Portraits/'+n,i,64,64)
            if face.getbbox():add(700+6*who+i-1,face,(48,48))
    chart=pic('Minigames/spring_boatJourneyMap')
    sea=Image.new('RGBA',(480,270),(47,79,156,255))
    sea.paste(chart.crop((74,0,554,112)),(0,0))
    sea.paste(chart.crop((74,607,554,765)),(0,112))
    add(958,sea,(240,135))
    for i in range(2):add(959+i,sub(chart,644+32*i,385,24,28))
    add(961,sub(chart,667,254,80,54),(44,30))
def objects():
    raw=xnb('Data/Objects').read();local=strings('Strings/Objects')
    def obj(key,ix):
        k=str(key).encode()
        r=Reader(raw.split(bytes([2,len(k)])+k+b'\x03\x02',1)[1])
        en=r.string();r.byte();tag=r.string().split(':')[1].split(']')[0]
        for _ in range(2):r.byte();r.string()
        r.i();price=r.i()
        tex=r.string().replace('\\','/') if r.byte() else 'Maps/springobjects'
        icon=r.i();add(ix,tile(tex,icon))
        return clean(local.get(tag,en)),price
    data=xnb('Data/Crops').read()
    crops={}
    for m in re.finditer(rb'\x02([\x01-\x1c])([a-zA-Z0-9_]+)\x03\x04',data):
        r=Reader(data[m.end():]); seasons=r.unpack(str(r.i())+'i');assert r.byte()==7
        times=r.unpack(str(r.i())+'i');reg=r.i();r.read(5);fruit=r.string()
        k=data.find(b'TileSheets',m.end())
        crops[m[2].decode()]=(sum(1<<s for s in seasons),times,reg,fruit,data[k+16])
    keys=[472,473,474,475,476,477,478,745,479,480,481,482,483,484,485,486,487,488,489,490,491,492,493,494,301,299,302,'CarrotSeeds','SummerSquashSeeds','BroccoliSeeds','PowdermelonSeeds']
    descriptions=[];items=[];seeds=[]
    for i,key in enumerate(keys):
        mask,times,reg,fruit,row=crops[str(key)]
        n,price=obj(fruit,240+i);items.append((n,price))
        _,buy=obj(key,271+i);buy=buy or 50;seeds.append(('С. '+n,buy))
        phases=list(np.cumsum(times))
        descriptions.append('{'+','.join(map(str,[mask,max(reg,0),buy*2,len(times),*phases]))+'}')
        for j in range(6):add(380+i*6+j,sub('TileSheets/crops',row%2*128+(j+1)*16,row//2*32,16,32))
    items+=seeds
    # Lumber, minerals, fish, forage, animal produce, bars and cooked goods.
    for j,key in enumerate([388,390,771,378,380,384,382,72,131,145,143,142,136,128,130,139,16,18,20,22,396,398,404,406,412,414,176,184,306,424,334,335,336,766,382,216,206,194,228,724,348,709]):
        items.append(obj(key,302+j))
    for i,k in enumerate([787,337,303,394,151,66,769,705,634,227,268,432,715,707,88,220,446,768,308,340,248,284,848,852,91,830,191,788,789,790,78,164,437,74,831,832,833,821,815,289,454,791]):
        items.append(obj(k,640+i))
    for j,key in enumerate(['831','833','476']):
        row=crops[key][-1]
        for i in range(6):add(682+j*6+i,sub('TileSheets/crops',row%2*128+(i+1)*16,row//2*32,16,32))
    print(len(items),'items')
    (root/'goods.inc').write_text('constexpr Crop crops[]={'+',\n'.join(descriptions)+'};\nconstexpr Item items[]={'+
        ',\n'.join('{"'+''.join('\\%03o'%c for c in lcd(n)[:24])+'",'+str(p)+'}' for n,p in items)+'};\n','ascii')
def extra():
    for j,(x,y) in enumerate([(80,32),(0,224),(48,32),(80,96),(0,0),(128,0)]):
        add(350+j,tile('TileSheets/weapons',47) if j==4 else sub('TileSheets/tools',x,y-1 if j in (0,2,3) else y))
    add(356,tile('TileSheets/weapons',0))
    for j,k in enumerate([294,343,674,751,290,764,765,32,390,40,44,2]):add(360+j,tile('Maps/springobjects',k))
    for j in range(4):add(372+j,sub('TerrainFeatures/tree1_'+['spring','summer','fall','winter'][j],0,0,48,96))
    for j in range(2):add(376+j,sub('TerrainFeatures/hoeDirt',32+64*j,16))
    for j in range(4):
        add(570+j,sub('Animals/White Chicken',16*j,0))
        add(574+j,sub('Animals/White Cow',32*j,0,32,32))
        add(578+j,tint(sub('Characters/Monsters/Green Slime',16*j,8,16,16),(.5,1.65,.43)))
    for j,n in enumerate(['Coop','Barn']):add(582+j,pic('Buildings/'+n))
    for j in range(2):add(584+j,sub('Buildings/Greenhouse',0,160*j,112,160))
    for j,k in enumerate([13,15,16,12,10,9,24,25,26,27]):add(586+j,tile('TileSheets/Craftables',k,16,32))
    add(596,sub('Maps/Mines/mine',48,112))
    add(597,sub('Maps/Mines/mine',48,96))
    add(598,tile('Maps/springobjects',599))
    add(599,tile('Maps/springobjects',8))
    add(600,sub('LooseSprites/Cursors',331,211,4,4))
    add(601,sub('LooseSprites/Cursors',211,428,8,8))
    add(602,sub('LooseSprites/Cursors',301,360,6,6))
    add(603,tile('Maps/springobjects',685))
if __name__=='__main__':
    title();farmer();people();objects();extra()
    (sd/'art.bin').write_bytes(bank)
    print(len(bank))
