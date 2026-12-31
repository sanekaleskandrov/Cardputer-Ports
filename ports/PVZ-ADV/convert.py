from assets import *
from elftools.elf.elffile import ELFFile
aa=Image.Resampling.LANCZOS
def library(f):
    """Keep English source copy in the SD bank, one pre-wrapped page per sector."""
    data=apk.read('assets/en.lproj/properties/LawnStrings.txt').decode('utf16').replace('\r','')
    strings=dict(re.findall(r'^\[([A-Z0-9_]+)\]\n(.*?)(?=^\[|\Z)',data,re.M|re.S))
    font=ImageFont.truetype('C:/Windows/Fonts/ARIALNB.TTF',11)
    widths={chr(i):max(2,round(font.getlength(chr(i)))) for i in range(32,127)}
    def wrap(s,width):
        s=s.translate(str.maketrans('“”‘’–—','""\'\'--')).replace('…','...').replace('{PLAYER_NAME}','neighbor')
        s=re.sub(r'\{[^}]*\}',' ',s).encode('ascii','replace').decode()
        line=''
        for word in s.split():
            trial=(line+' '+word).strip()
            if sum(widths[c] for c in trial)>width:
                yield line;line=word
            else:line=trial
        if line:yield line
    def write(lines,num,flags=0):
        block=bytes([num,flags])+b''.join(line.encode()+b'\0' for line in lines)
        assert len(block)<512
        f.write(block.ljust(512,b'\0'))
    assert f.tell()==21*240*135*2
    f.write(bytes(-f.tell()%512))
    order=[k[:-12] for k in strings if k.endswith('_DESCRIPTION') and not k.startswith('ACHIEVEMENT')][:75]
    assert order[0]=='PEASHOOTER' and order[74]=='BOSS'
    order[2:4]=['CHERRY_BOMB','WALL_NUT']
    order[5:8]=['SNOW_PEA','CHOMPER','REPEATER']
    order[46:49]=['SPIKEROCK','COB_CANNON','IMITATER']
    order[52:54]=['POLE_VAULTING_ZOMBIE','BUCKETHEAD_ZOMBIE']
    order[64:69]=['JACK_IN_THE_BOX_ZOMBIE','BALLOON_ZOMBIE','DIGGER_ZOMBIE','POGO_ZOMBIE','ZOMBIE_YETI']
    awards=[k[:-6] for k in strings if k.startswith('ACHIEVEMENT_') and k.endswith('_TITLE')]
    talks=[k for k in strings if re.fullmatch('CRAZY_DAVE_[0-9]+',k)]
    with (root/'library.h').open('w') as header:
        print('constexpr int libraryBlock=%d,awardCount=%d,talkCount=%d;'%(f.tell()//512,len(awards),len(talks)),file=header)
        for i,k in enumerate(talks):print('constexpr int line%s=%d;'%(k[11:],i),file=header)
    for k in order+awards:
        description=strings[k+'_DESCRIPTION']
        if k in awards:description=strings[k+'_TITLE']+' - '+description
        lines=list(wrap(description,216))
        assert 0<len(lines)<=32,(k,len(lines))
        for page in range(4):write(lines[page*8:page*8+8],(len(lines)+7)//8)
    for k in talks:
        s=strings[k];lines=list(wrap(s,130))
        assert len(lines)<=8,(k,lines)
        write(lines,len(lines),5 if '{SCREAM' in s or '{SHAKE}' in s else 7 if '{SHOW_' in s else 1 if len(lines)<3 else 10)
    print('Almanac:',len(order),'entries,',len(awards),'achievements,',len(talks),'lines by Dave')
def rgb565(pic):
    r,g,b=np.asarray(pic.convert('RGB'),dtype='uint16').transpose(2,0,1)
    return (((r>>3)<<11)|((g>>2)<<5)|(b>>3)).astype('<u2').tobytes()
def fields():
    with (out/'LAWNS.BIN').open('wb') as f:
        for i,k in enumerate(['1','2','3','4','5','6BOSS','_GREENHOUSE','1UNSODDED','_MUSHROOMGARDEN']):
            im=image('BACKGROUND'+k)
            if i in (6,8):pic=im.resize((240,135),aa)
            else:
                # Align the nine columns in the three layouts with x=27..216.
                rect=(120,0,623,320) if i not in (4,5) else (122,0,624,320)
                pic=Image.new('RGB',(240,135))
                pic.paste(im.crop(rect).resize((240,118),aa),(0,17))
            f.write(rgb565(pic))
        title=image('TITLESCREEN').resize((240,135),aa)
        logo=image('PVZ_LOGO').resize((158,27),aa)
        title.alpha_composite(logo,(41,6))
        f.write(rgb565(title))
        for key in ('STORE_BACKGROUND','STORE_BACKGROUNDNIGHT','AQUARIUM1'):
            f.write(rgb565(image(key).resize((240,135),aa)))
        for j in (1,3):
            grass=image('BACKGROUND1UNSODDED')
            turf=image('SOD%dROW'%j)
            grass.alpha_composite(turf,(171,174-turf.height//2))
            pic=Image.new('RGB',(240,135))
            pic.paste(grass.crop((120,0,623,320)).resize((240,118),aa),(0,17))
            f.write(rgb565(pic))
        for key in ('ZOMBIE_NOTE1','ZOMBIE_NOTE2','ZOMBIE_NOTE3','ZOMBIE_NOTE4','ZOMBIE_FINAL_NOTE','CREDITS_ZOMBIENOTE'):
            note=image('ZOMBIE_NOTE')
            note.alpha_composite(image(key),(31,20))
            pic=image('BACKGROUND1').crop((120,0,623,320)).resize((240,135),aa)
            pic=ImageEnhance.Brightness(pic).enhance(.35)
            pic.alpha_composite(note.resize((172,111),aa),(34,4))
            f.write(rgb565(pic))
        library(f)
def spritebank():
    bank=bytearray();coords=[]
    def add(im,w,h):
        if isinstance(im,str):im=image(im)
        im=im.crop(im.getbbox())
        im=im.resize((w,h),aa)
        a=np.array(im,dtype='uint16')
        # 1 bit cutout alpha, palette-free RGB565. Zero is transparent.
        color=np.frombuffer(rgb565(im),'<u2').copy()
        color[color==0]=1;color[a[:,:,3].ravel()<108]=0
        coords.append((len(bank)//2,w,h));bank.extend(color.tobytes())
    for i in range(49):
        im=image('CACHED_PLANT_%02d'%i)
        w,h=im.size
        ratio=min(.51,21/w,21/h)
        x,y=max(8,round(w*ratio)),max(7,round(h*ratio))
        if i in (16,21,30,46):x=21
        if i==47:x,y=39,18
        add(im,x,y)
    for i in range(26):
        im=image('CACHED_ZOMBIE_%02d'%i)
        w,h=im.size
        ratio=min(.435,31/w,34/h)
        if i==23:ratio=min(39/w,40/h)
        if i==25:ratio=min(51/w,60/h)
        add(im,round(w*ratio),round(h*ratio))
    for i in range(3):add('CACHED_MOWER_'+str(i),17,14)
    sun=image('REANIM_SUN3')
    sun.alpha_composite(image('REANIM_SUN2'),(11,10))
    small=image('REANIM_SUN1').resize((32,32),aa);sun.alpha_composite(small,(16,15))
    add(sun,16,16)
    for k in ['REANIM_COIN_GOLD_DOLLAR','SHOVEL_HI_RES','BRAIN','REANIM_DIAMOND']:
        add(k,13,13)
    add(image('TOMBSTONES').crop((0,0,46,49)),18,20)
    for j in range(3):add(image('SCARY_POT').crop((43*j,54,43*j+43,108)),17,20)
    for n,size in [('PROJECTILEPEA',5),('PROJECTILESNOWPEA',5),('REANIM_FIREPEA',7),('REANIM_CABBAGEPULT_CABBAGE',7),('REANIM_CORNPULT_KERNAL',5),('REANIM_CORNPULT_BUTTER',7),('REANIM_MELONPULT_MELON',9),('PROJECTILE_STAR',7),('PUFFSHROOM_PUFF1',6),('PROJECTILECACTUS',5),('REANIM_ZOMBIE_BOSS_FIREBALL',20),('REANIM_ZOMBIE_BOSS_ICEBALL',20),('REANIM_PORTAL_CIRCLE_OUTER',20),('REANIM_PORTAL_SQUARE_OUTER',20)]:
        if n=='REANIM_PORTAL_SQUARE_OUTER':n='REANIM_PORTAL_SQUARE_CENTER'
        assert 'IMAGE_'+n in regions,n
        add(n,size,size)
    seed=image('SEEDPACKETS')
    for i in range(49):
        x=i%4*54;y=i//4*35
        add(seed.crop((x,y,x+54,y+35)),19,13)
    add('CRATER',20,13)
    add('LEADERBOARD_LEADERBOARD_SIGN',104,28)
    for k in ('TOPLEFT','TOPMIDDLE','TOPRIGHT','CENTERLEFT','CENTERMIDDLE','CENTERRIGHT','BOTTOMLEFT','BOTTOMMIDDLE','BOTTOMRIGHT'):
        add('DIALOG_'+k,14,12)
    add(image('CONVEYORBELT_BELT').transpose(Image.Transpose.ROTATE_90),40,19)
    add('DAN_SUNBANK',42,15)
    add('SEEDCHOOSER_BUTTON',38,12)
    add('ALMANAC_PAPER',19,19)
    add('SHOVELBANK',23,17)
    print(len(coords),'sprites,',len(bank),'bytes')
    assert len(bank)<131072
    with (out/'SPRITES.BIN').open('wb') as f:
        f.write(bank)
        font=ImageFont.truetype('C:/Windows/Fonts/ARIALNB.TTF',11)
        for i in range(256):
            c=bytes([i]).decode('cp1251','replace')
            tile=Image.new('L',(12,12))
            ImageDraw.Draw(tile).text((0,-1),c,font=font,fill=255)
            f.write(bytes([max(2,round(font.getlength(c)))]))
            f.write((((np.array(tile,dtype='i').reshape(-1,4)+42)//85)@[1,4,16,64]).astype('u1').tobytes())
    return coords,len(bank)//2
def tables():
    b=ZipFile(work/'arm.apk').read('lib/arm64-v8a/libpvz.so')
    elf=ELFFile(io.BytesIO(b));sym=elf.get_section_by_name('.dynsym')
    def table(name,cols):
        e=sym.get_symbol_by_name(name)[0].entry;offset=next(elf.address_offsets(e.st_value))
        return np.frombuffer(b,'<i4',e.st_size//4,offset).reshape(-1,cols)
    plants=table('gPlantDefs',12)[:49]
    zom=table('gZombieDefs',8)
    allowed=table('gZombieAllowedLevels',51)
    waves=table('gZombieWaves',50)[0]
    assert np.array_equal(allowed[:,0],np.arange(33))
    print('Adventure:',sum(waves),'waves')
    with (root/'data.h').open('w') as f:
        def arr(name,values,typ='int'):
            print('constexpr '+typ+' '+name+'[]={'+','.join(str(int(v)) for v in values)+'};',file=f)
        arr('cost',plants[:,6]);arr('recharge',plants[:,7]//5)
        arr('cadence',plants[:,9]//5)
        arr('waveCount',waves)
        stand=np.frombuffer(obb.read('laststand.dat'),'<i4').reshape(6,159)
        assert np.all(stand[:,0]==-255)
        for label,j in [('standField',1),('standSun',2),('standBonus',3),('standWaves',7),('standFlags',9),('standSlots',10)]:
            arr(label,stand[:,j])
        arr('standCards',stand[:,15:23].flatten(),'int8_t')
        print('constexpr struct PoolEntry {signed char id;unsigned char value;uint16_t first;int weight;} standPool[][17]={',file=f)
        for row in stand[:,23:].reshape(6,17,8):
            print('{'+','.join('{%d,%d,%d,%d}'%(v[0],v[2],v[3],v[4]) for v in row)+'},',file=f)
        print('};',file=f)
        arr('allowed',[sum(int(allowed[j,i])<<j for j in range(26)) for i in range(1,51)],'unsigned')
        for n,i in [('threat',2),('debut',3),('earliest',4),('frequency',5)]:arr(n,zom[:,i])
        for n in ('Starfruit','Wallnut','SunFlower'):
            arr('art'+n,table('gArtChallenge'+n,54)[0])
        coords,n=spritebank()
        from timeline import bake
        bake(coords,rgb565)
        print('constexpr unsigned spritePixels=%d;'%n,file=f)
        print('constexpr struct Sprite {uint16_t offset; uint8_t w,h;} sprites[]={',file=f)
        for item in coords:print('{%d,%d,%d},'%item,file=f)
        print('};',file=f)
if __name__=='__main__':
    fields()
    if '--fields' in sys.argv:sys.exit()
    tables()
    sav=out/'LAWN.SAV'
    if not sav.exists():sav.write_bytes(b''.join(b'PVZADV01'+bytes([b])+bytes(65*512-9) for b in range(2)))
